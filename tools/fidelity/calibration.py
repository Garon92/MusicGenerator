"""Blind-to-version calibration on matched pairs of songs and fresh artists.

Distance to real-world feature distributions is a diagnostic only. This module
never fills in subjective marks, including if all its checks succeed.
"""
import argparse
import json
from statistics import fmean, stdev
from pathlib import Path
import numpy as np
from references import (LABELS, table, read_samples, read_generated, evaluate,
                        GROUPS, control, distance, energy, family_neighbours, accuracy, tempo_gap)
from measure import save
from report import index, TRAITS, musical_score, paired, digest
from verify122 import check_previous_rules, measurement_digest
from inputs import fileset

# Dimensions of GROUPS after the sine/cosine expansion of tempo.
AXES = {'spectrum':[0,1,2,3], 'production':[4,5,6,7,11],
        'rhythm':[8,9,10,17], 'tonality':[12,13,14,15,16]}


def pair_control(train, test):
    """E for all unordered real pairs against exactly the same new artists."""
    if len(train)<6 or len(test)<4:
        raise ValueError('Too few reference artists')
    i,j = np.triu_indices(len(train),1)
    cross = distance(train,test).mean(axis=1)
    result = cross[i]+cross[j] - .5*distance(train,train)[i,j] - distance(test,test).mean()
    return np.maximum(result,0.)


def calibrated(train, test, before, after):
    if len(before)!=2 or len(after)!=2:
        raise ValueError('The real and generated subsets must have equal sizes')
    natural=pair_control(train,test)
    energies=[energy(a,test) for a in (before,after)]
    # A *distance*, not probability or accuracy. Ratio one means the
    # distance of a typical pair of recorded artists in this genre.
    typical=float(np.median(natural))
    if typical <= 0:
        raise ValueError('Degenerate natural variation')
    return [round(x/typical,5) for x in energies],round(float(np.quantile(natural,.95))/typical,5)


def audio_scores(frame, rates, k, row, matrix, before, after):
    train,test=matrix['train'],matrix['test']
    reference=frame[k]
    if reference['proxy'] in ('both','recording'):
        row['audio_status']='proxy'
        return
    if k not in train:
        row['audio_status']='insufficient'
        return
    row['audio_status']='selected' if rates['train'].get(k,0)>=.6 else 'exploratory'
    for split in ('train','test'):
        if k in rates[split]:
            row['neighbor_'+split]=round(rates[split][k],5)
    samples=[train[k],test[k],before,after]
    subsets={'relative':list(range(train[k].shape[1])), **AXES}
    for name,dims in subsets.items():
        values,limit=calibrated(*(a[:,dims] for a in samples))
        row[name+'_old'],row[name+'_new']=values
        row[name+'_p95']=limit
    for name,s in [('old',before),('new',after)]:
        row['audio_'+name]=round(100/(1+energy(s,test[k])),5)


def check_renders(folder, labels):
    """Same complete songs and lengths as requested by audio.py, including its rounding."""
    seeds={str(975731+7919*i) for i in (410,411)}
    lengths={}
    for row in table(folder/'probe.tsv'):
        if row['seed'] in seeds:
            lengths[row['style'],row['seed']]=int(float(row['start'])+float(row['seconds']))
    if set(lengths)!={(k,s) for k in labels for s in seeds}:
        raise ValueError('Missing score for a full render')
    for path in (folder/'audio').glob('*.json'):
        record=json.loads(path.read_text())
        key=record['style'],str(record['seed'])
        if key not in lengths or lengths.pop(key)!=record['seconds']:
            raise ValueError(f'Unexpected render or duration: {path}')
    if lengths:
        raise ValueError('Missing full renders')


def evaluate_audio(ref, folder, version, *, omit_pulse=True):
    labels=index(LABELS)
    used=set()
    samples=read_samples(ref,'acoustic',used)
    artists=read_samples(ref,'artist',used)
    convert,matrices,rates,_=evaluate(labels,'acoustic',samples,True,omit_pulse=omit_pulse)
    train,test=matrices['train'],matrices['test']
    if sum(map(len,GROUPS))!=17 or GROUPS[2][-1]!='tempo':
        raise ValueError('Update projection indices for new extractor')
    allowed={k for k in train if labels[k]['proxy'] not in ('both','recording')
             and rates['train'].get(k,0)>=.60}
    validation=control(labels,'acoustic',train,test,allowed)
    # How sensitive is this to the small number of substitute *neighbours*?
    direct={k:v for k,v in samples.items() if labels[k]['proxy'] not in ('both','recording')}
    _,raw,rate,_=evaluate(labels,'acoustic',direct,True,omit_pulse=omit_pulse)
    validation['without_proxies']=control(labels,'acoustic',raw['train'],raw['test'],
                                         {k for k,x in rate['train'].items() if x>=.60})
    # Negative control: different style from the same family. Compare all
    # who have data, not only the easiest pairs. Freeze rivals on train.
    rival=dict(family_neighbours(labels,train))
    for label,dims in AXES.items():
        a,b=({k:x[:,dims] for k,x in part.items()} for part in (train,test))
        scores=[np.mean([accuracy(k,j,a,b,False) for j in rival[k]]) for k in allowed]
        validation[label+'_neighbor']=round(float(np.mean(scores)),6)
    versions=[]
    for name in ('base',version):
        source=folder/(name+'-fresh')
        check_renders(source,labels)
        versions.append(read_generated(source))
    counts=index(ref/'counts.tsv')
    if set(counts)!=set(labels):
        raise ValueError('Missing labels')
    records={}
    for k in labels:
        row=dict(counts[k])
        for source,mapping in [('acoustic',samples),('artist',artists)]:
            for split in ('train','test'):
                n=len(mapping.get(k,{}).get(split,[]))
                if int(row[source+'_'+split])!=n:
                    raise ValueError(f'Incorrect reference count: {k} {source} {split}')
        audio=[]
        bpm=[]
        for tempo, rendered in versions:
            start={str(975731+7919*i) for i in range(410,450)}
            seeds=sorted(start,key=int)[:2]
            if set(tempo[k])!=start or set(rendered[k])!=set(seeds):
                raise ValueError('Unpaired validation data: '+k)
            audio.append(convert([rendered[k][s] for s in seeds]))
            bpm.append([tempo[k][s] for s in sorted(start)])
        audio_scores(labels,rates,k,row,matrices,*audio)
        # Proxy mappings are never substituted. The two sources need not
        # describe the same population, so prefer the artist summary and
        # state which source was used.
        for source,mapping,proxy in [('artist',artists,'artist'),('acoustic',samples,'recording')]:
            if k not in mapping or labels[k]['proxy'] in ('both',proxy):
                continue
            reference=[float(x['tempo']) for x in mapping[k]['test']]
            if len(reference)<4:
                continue
            row['bpm_source']=source
            row['bpm_old'],row['bpm_new']=[round(tempo_gap(x,reference),5) for x in bpm]
            break
        records[k]=row
    return validation, records


def assemble(folder,version,output):
    # Reproduce the historical test as a second independent constraint.
    # Only the comparable profile is used for interpreting the new audio.
    _assemble(folder,version,output/'legacy17',omit_pulse=False)
    _assemble(folder,version,output,omit_pulse=True)


def _assemble(folder,version,output,*,omit_pulse):
    ref=folder/'ref'
    validation,rows=evaluate_audio(ref,folder,version,omit_pulse=omit_pulse)
    labels=index(TRAITS)
    scores={}
    manifest={'reference':fileset(ref,[ref/'acoustic.tsv',ref/'artists.tsv',ref/'counts.tsv']),
              'measurement':measurement_digest(),'engine':digest()}
    for name,key in [('base','old'),(version,'new')]:
        run=folder/name
        assets=run/'app/src/main/assets/bank'
        manifest[key+'_renderer']=fileset(run,[run/'mgen',run/'probe',*assets.glob('*.mgi')])
        paths=[]
        for suffix,n,start,target in [('',100,0,'score'),('-fresh',40,410,'fresh')]:
            d=folder/(name+suffix)
            ranks=index(d/'rank.tsv')
            songs=musical_score(d,n,start)
            if not suffix:
                scores[key]=songs
            paths.extend([d/'rank.tsv',d/'songs.tsv',d/'probe.tsv'])
            if set(songs)!=set(labels) or set(ranks)!=set(labels):
                raise ValueError('Wrong style set')
            for k,entry in ranks.items():
                rows[k][target+'_'+key]=float(entry['proxy'])
                if not suffix:
                    for part in ('groove','shape','focus','clean','acc','separation'):
                        rows[k][part+'_'+key]=float(entry[part])
                    rows[k]['issue_'+key]=entry['reason']
        paths.extend((folder/(name+'-fresh')/'audio').glob('*.json'))
        manifest[key]=fileset(folder,paths)
    ordered=sorted(rows.values(),key=lambda x:x['score_old'])
    for r in ordered:
        k=r['style']
        changes=[scores['new'][k][s]-v for s,v in scores['old'][k].items()]
        r['paired_change']=round(fmean(changes),5)
        r['paired_upper']=round(fmean(changes)+1.984*stdev(changes)/np.sqrt(len(changes)),5)
    previous=check_previous_rules(ordered,validation)
    selected=[r for r in ordered if r['audio_status']=='selected']
    direct=[r for r in ordered if 'audio_new' in r]
    stats=[]
    for group,metrics in [('all',ordered),('weakest38',ordered[:38]),('selected',selected),('direct',direct)]:
        fields=('score','fresh') if group in ('all','weakest38') else ('audio','relative',*AXES.keys())
        for field in fields:
            item=paired(metrics,group+'_'+field,field+'_old',field+'_new')
            sign=1 if field in ('score','fresh','audio') else -1
            item['improved']=sum(1 for r in metrics if (r[field+'_new']-r[field+'_old'])*sign>0)
            if field in ('relative',*AXES.keys()):
                for key in ('new','old'):
                    item['outside_'+key]=sum(1 for r in metrics if r[field+'_'+key]>r[field+'_p95'])
            stats.append(item)
    for r in ordered:
        r['name']=labels[r['style']]['name']
    keys=dict.fromkeys(k for r in ordered for k in r)
    output.mkdir(parents=True,exist_ok=True)
    save(output/'calibration.tsv',[{**keys,**r} for r in ordered])
    summary=dict(profile='comparable16' if omit_pulse else 'legacy17',
                 artifacts=manifest,validation=validation,stats=stats,previous_rules=previous)
    (output/'calibration.json').write_text(json.dumps(summary,indent=2,ensure_ascii=False,allow_nan=False)+'\n')
    print(json.dumps(validation,indent=2))
    for item in stats:
        print(*[item[k] for k in ('metric','count','before','after','improved')])


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root',required=True,type=Path)
    p.add_argument('--version',default='candidate')
    p.add_argument('--out',required=True,type=Path)
    a=p.parse_args()
    assemble(a.root,a.version,a.out)

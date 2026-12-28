"""Public build gate. No participant responses or subjective ratings assumed.

Run --record locally after completing the measurements. The default CI command
only verifies results. Historical listening studies use verify122 separately.
"""
import argparse
import csv
import io
from collections import Counter
import json
import math
import re
from pathlib import Path
from statistics import fmean, median

from inputs import fileset
from report import ROOT, TRAITS, digest, index, read
from verify122 import check_previous_rules, measurement_digest

HERE = Path(__file__).resolve().parent
OUT = ROOT / 'docs/fidelity/122-release'
BATCHES = {'0':100, '410':40, '2000':100}


def ensure(ok, text):
    if not ok:
        raise ValueError(text)


def snapshot(out):
    files = [p for p in out.rglob('*') if p.suffix in ('.tsv', '.json') and p.name != 'release.json']
    scripts = [HERE/name for name in ('association122.py', 'tempo122.py', 'release122.py',
                                       'inputs.py', 'arrangement122.cpp', 'contrast_scores122.py',
                                       'timbre122.cpp', 'timbre122.py')]
    return dict(engine=digest(), measurement=measurement_digest(), checks=fileset(HERE,scripts),
                tables=fileset(out,files))


def table_checks(out, labels, artifacts):
    primary = None
    for folder,profile in [(out,'comparable16'),(out/'legacy17','legacy17')]:
        data = json.loads((folder/'calibration.json').read_text())
        rows = index(folder/'calibration.tsv')
        ensure(set(rows)==labels and data['profile']==profile, 'Wrong comparison sample')
        for k in ('engine','measurement'):
            ensure(data['artifacts'][k]==artifacts[k], 'Stale '+k)
        old = check_previous_rules(rows.values(),data['validation'])
        ensure(old['passed'] and old==data['previous_rules'], 'Paired regression: '+profile)
        if primary is None:
            primary, first = rows, data['artifacts']
        else:
            ensure(data['artifacts']==first, 'Different recordings for the two profiles')
    sources=json.loads((out/'score-inputs.json').read_text())
    ensure(sources['base_inputs']==first['old'] and sources['new_inputs']==first['new']
           and sources['engine']==first['engine'], 'Wrong source observations')
    return primary


def scores(out, labels, primary):
    records = list(read(out/'scores.tsv'))
    ensure(len(records)==len(labels)*len(BATCHES), 'Invalid number of score rows')
    results = {}
    for batch,count in BATCHES.items():
        subset=[r for r in records if r['start']==batch]
        ensure(len(subset)==len(labels) and {r['style'] for r in subset}==labels,
               'Missing styles at index '+batch)
        for r in subset:
            ensure(int(r['songs_per_style'])==count and all(0<=float(r[k])<=100 for k in ('app','base')),
                   'Invalid score or batch size')
            if batch!='2000':
                prefix='score_' if batch=='0' else 'fresh_'
                item=primary[r['style']]
                ensure(r['app']==item[prefix+'new'] and r['base']==item[prefix+'old'],
                       'Scores do not match calibration')
        before,after = ([float(r[k]) for r in subset] for k in ('base','app'))
        improved=sum(b>a for a,b in zip(before,after))
        ensure(improved>len(labels)/2 and fmean(after)>fmean(before),'Score regression at '+batch)
        results[batch]=dict(songs=count*len(labels),improved=improved,
                            before=round(fmean(before),6),after=round(fmean(after),6))
    return results


def centered_ranks(xs):
    ensure(all(math.isfinite(x) for x in xs),'Non-finite profile')
    ranks={}
    count=0
    for value,n in sorted(Counter(xs).items()):
        ranks[value]=count+(n+1)/2
        count+=n
    return [ranks[x]-(len(xs)+1)/2 for x in xs]


def rho(xs,ys):
    a,b=centered_ranks(xs),centered_ranks(ys)
    denom=math.sqrt(sum(x*x for x in a)*sum(y*y for y in b))
    ensure(len(a)==len(b) and denom>0,'Undefined Spearman correlation')
    return sum(x*y for x,y in zip(a,b))/denom


def correlation(folder,direct):
    sample={key:index(folder/'profiles.tsv',source=key) for key in ('base','candidate','test')}
    ensure(all(set(x)==direct for x in sample.values()),'Association profiles differ')
    controls=list(read(folder/'permutations.tsv'))
    ensure(len(controls)==4,'Incomplete permutations')
    features=list(read(folder/'features.tsv'))
    ensure(len({r['feature'] for r in features})==len(features)==17 and
           not any(r['feature']=='pulse' for r in features),'Wrong acoustic dimensions')
    means={}
    for version in ('base','candidate'):
        total=0.
        for r in features:
            field=r['feature']
            weight=.5 if field in ('tempo_sin','tempo_cos') else 1.
            value=rho(*([float(sample[k][s][field]) for s in sorted(direct)] for k in (version,'test')))
            ensure(weight==float(r['weight']) and abs(value-float(r[version]))<=5.1e-8,
                   'Incorrect correlation for '+field)
            total+=weight*value
        means[version]=round(total/16,7)
        tests={r['shuffle']:r for r in controls if r['version']==version}
        ensure(set(tests)=={'global','family'},'Missing shuffle control')
        for row in tests.values():
            ensure(means[version]==float(row['mean_rho']),'Wrong permutation statistic')
            if version=='candidate':
                ensure(.001<=float(row['p_upper'])<.05 and means[version]>float(row['null_p975']),
                       'Insufficient evidence against shuffled labels')
    ensure(means['candidate']>means['base'],'No gain in association')
    return means


def check_arrangements(out,labels):
    arrangement=list(read(out/'arrangement.tsv'))
    expected={(s,str(975731+7919*i)) for s in labels for i in (410,411)}
    ensure(len(arrangement)==len(expected) and {(r['style'],r['seed']) for r in arrangement}==expected,
           'Missing arrangement controls')
    changed=[]
    for r in arrangement:
        ensure(all(re.fullmatch('[a-f0-9]{64}',r[name+'_sha256']) for name in ('base','final','touch')),
               'Invalid arrangement digest')
        same=r['base_sha256']==r['touch_sha256']
        ensure(same==(r['style'] not in ('flamenco','popballad')), 'Unexpected reuse of audio descriptors')
        if not same:
            changed.append(r['style']+'-'+r['seed']+'.json')
    sources=json.loads((out/'score-inputs.json').read_text())
    ensure(sorted(changed)==sorted(sources['replaced_descriptors']) and
           len(expected)-len(changed)==sources['reused_descriptors'],'Inconsistent audio reuse count')


def assessment(out,artifacts):
    labels=set(index(TRAITS))
    ensure(len(labels)==150,'Wrong catalogue')
    primary=table_checks(out,labels,artifacts)
    result=dict(batches=scores(out,labels,primary))
    folder=out/'association'
    placement=index(folder/'styles.tsv')
    direct={k for k,r in primary.items() if r['audio_status'] in ('selected','exploratory')}
    ensure(set(placement)==labels and len(direct)>=104 and
           {k for k,r in placement.items() if r['status']=='direct'}==direct,
           'Missing or substituted acoustic evidence')
    tempo=index(out/'tempo/tempo.tsv')
    ensure(set(tempo)==labels,'Missing tempo measurements')
    measured={s for s in labels if primary[s]['bpm_source']}
    ensure(len(measured)>=147,'Lost tempo evidence')
    for s,r in tempo.items():
        if s in measured:
            ensure(r['kind']=='direct' and r['source']==primary[s]['bpm_source'] and
                   all(float(r['fresh_gap_'+v])==float(primary[s]['bpm_'+v]) for v in ('old','new')),
                   'Mismatched tempo reference')
        else:
            ensure(r['kind']=='proxy','Indirect tempo counted as direct')
    result['tempo_direct']=len(measured)
    check_arrangements(out,labels)
    result['rho']=correlation(folder,direct)
    result['coverage']=dict(Counter(r['status'] for r in placement.values()))
    closer=sum(float(primary[k]['relative_new'])<float(primary[k]['relative_old']) for k in direct)
    ensure(closer>len(labels)/2,'No catalogue majority closer to references')
    result['closer']=closer
    for mode in ('all','family'):
        stats={}
        for v in ('base','candidate'):
            ranks=[]
            for k in sorted(direct):
                r=placement[k]
                n=len(direct) if mode=='all' else sum(placement[j]['family']==r['family'] for j in direct)
                rank=float(r[v+'_'+mode+'_rank'])
                ensure(n==int(r[mode+'_n']) and n>1 and 1<=rank<=n,'Invalid competitor count or rank')
                frac=1-(rank-1)/(n-1)
                ensure(abs(frac-float(r[v+'_'+mode+'_fraction_beaten']))<=5.1e-8,'Invalid comparison fraction')
                ranks.append((rank,frac))
            stats[v]=dict(median_rank=median(x for x,y in ranks),top1=sum(x==1 for x,y in ranks),
                          ahead_of_most=sum(y>.5 for x,y in ranks),fraction=round(fmean(y for x,y in ranks),7))
        ensure(stats['candidate']['fraction']>stats['base']['fraction'] and
               stats['candidate']['ahead_of_most']>len(direct)/2,'No majority gain against '+mode)
        result[mode]=stats
    return result


def scorecard(out):
    """One line for every option in the app. Preserve empty observations."""
    values=index(out/'calibration.tsv')
    tempo=index(out/'tempo/tempo.tsv')
    notes=index(out/'timbre/timbre.tsv')
    ranks=index(out/'association/styles.tsv')
    ensure(set(values)==set(tempo)==set(notes)==set(ranks)==set(index(TRAITS)),'Missing scorecard row')
    axes=('spectrum','production','rhythm','tonality')
    result=io.StringIO()
    writer=csv.writer(result,delimiter='\t',lineterminator='\n')
    writer.writerow(['styl','kód','skupina','přímí_interpreti','srovnání','partitura_1.21','partitura_1.22',
                     'zvuk_1.21','zvuk_1.22','mez_p95','oblasti_do_p95_1.21','oblasti_do_p95_1.22',
                     'mimo_p95_1.22','pořadí_1.21','pořadí_1.22','nejbližší_jiný_styl','medián_BPM',
                     'medián_BPM_interpretů','akustičnost_interpretů','tóny_akustických_nástrojů'])
    for k,row in values.items():
        rank,t,n=ranks[k],tempo[k],notes[k]
        audio=rank['status']=='direct'
        direct=t['kind']=='direct'
        ensure(audio==bool(row['relative_new']),'Invalid direct reference: '+k)
        ensure(direct or not audio,'Conflicting sources: '+k)
        status='zvuk a tempo' if audio else 'tempo a obsazení' if direct else 'jen náhradní data'
        distant={v:[x for x in axes if float(row[x+'_'+v])>float(row[x+'_p95'])]
                 for v in ('old','new')} if audio else {}
        names=dict(spectrum='spektrum',production='produkce',rhythm='rytmus',tonality='tonalita')
        rival=rank['candidate_all_nearest_other']
        writer.writerow([row['name'],k,rank['family'],row['direct'],status,row['score_old'],row['score_new'],
                         row['relative_old'],row['relative_new'],row['relative_p95'],
                         *[len(axes)-len(distant[v]) if audio else '' for v in ('old','new')],
                         ', '.join(names[x] for x in distant.get('new',[])),
                         rank['base_all_rank'],rank['candidate_all_rank'],values[rival]['name'] if rival else '',
                         t['pooled_new_bpm_p50'],t['reference_bpm_p50'] if direct else '',
                         n['artist_acousticness_median'] if n['artist_status']=='direct' else '',
                         round(float(n['new_acoustic_source_share']),6)])
    return result.getvalue()


def verify(out,record=False):
    path=out/'release.json'
    card=out/'katalog.tsv'
    if record:
        card.write_text(scorecard(out),encoding='utf-8')
    artifacts=snapshot(out)
    if not record:
        previous=json.loads(path.read_text())
        ensure(previous['artifacts']==artifacts,'Engine, measurements or results have changed')
    ensure(card.read_text(encoding='utf-8')==scorecard(out),'Incorrect catalogue summary')
    current=dict(artifacts=artifacts,results=assessment(out,artifacts))
    if record:
        path.write_text(json.dumps(current,indent=2,allow_nan=False)+'\n')
    else:
        ensure(previous==current,'Release summary does not match the observations')
    return current['results']


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--record',action='store_true',help='Save verified local measurements')
    print(json.dumps(verify(OUT,parser.parse_args().record),indent=2))

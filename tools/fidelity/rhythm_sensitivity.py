"""Descriptive rhythm sensitivity check. The original catalogue scores remain frozen."""
from argparse import ArgumentParser
import csv
import json
from pathlib import Path
from statistics import median, fmean

from calibration import AXES, calibrated, check_renders
from inputs import fileset
from references import GROUPS, LABELS, evaluate, read_generated, read_samples
from report import index


def dimensions():
    if GROUPS[2] != ('onsets','pulse','tempo') or AXES['rhythm']!=[8,9,10,17]:
        raise ValueError('Check column names and the tempo circle')
    groups={'onsets':[8],'pulse':[9],'tempo':[10,17]}
    yield 'rhythm',AXES['rhythm']
    for name,cols in groups.items():
        yield 'without_'+name,[x for x in AXES['rhythm'] if x not in cols]
        yield name,cols


def read(folder,version,docs):
    original=json.loads((docs/'calibration.json').read_text())['artifacts']
    ref=folder/'ref'
    if fileset(ref,[ref/p for p in ('artists.tsv','acoustic.tsv','counts.tsv')])!=original['reference']:
        raise ValueError('Reference pool changed')
    labels=index(LABELS)
    samples=read_samples(ref,'acoustic',set())
    project,matrices,_,_=evaluate(labels,'acoustic',samples,True)
    versions=[]
    for name,key in [('base','old'),(version,'new')]:
        fresh=folder/(name+'-fresh')
        check_renders(fresh,labels)
        files=[d/path for d in (folder/name,fresh) for path in ('probe.tsv','rank.tsv','songs.tsv')]
        if fileset(folder,[*files,*(fresh/'audio').glob('*.json')])!=original[key]:
            raise ValueError('Audio or measurement changed')
        versions.append(read_generated(fresh)[1])
    for k,data in index(docs/'calibration.tsv').items():
        if data['audio_status'] not in ('selected','exploratory'):
            continue
        tracks=[[source[k][s] for s in sorted(source[k])] for source in versions]
        frames=[matrices[split][k] for split in ('train','test')]+list(map(project,tracks))
        record={'style':k,'name':data['name'],'scope':data['audio_status']}
        for key in ('onsets','pulse','hpcp','chordRate','dynamics','centroid'):
            for tag,group in zip(('ref','old','new'),[samples[k]['test'],*tracks]):
                record[key+'_median_'+tag]=round(median(float(r[key]) for r in group),7)
        for label,cols in dimensions():
            values,limit=calibrated(*(x[:,cols] for x in frames))
            for tag,x in zip(('old','new','p95'),[*values,limit]):
                field=label+'_'+tag
                if label=='rhythm' and float(data[field])!=x:
                    raise ValueError('Original calibration could not be replicated')
                record[field]=x
        yield record


def summary(rows):
    for scope in ('all','selected'):
        group=[r for r in rows if scope=='all' or r['scope']==scope]
        for k,_ in dimensions():
            def outside(label):
                return {r['style'] for r in group if r[label+'_new']>r[label+'_p95']}
            orig,current=outside('rhythm'),outside(k)
            yield dict(scope=scope,n=len(group),dimensions=k,
                       old_mean=round(fmean(r[k+'_old'] for r in group),5),
                       new_mean=round(fmean(r[k+'_new'] for r in group),5),
                       old_above=sum(r[k+'_old']>r[k+'_p95'] for r in group),
                       new_above=len(current),still_above=len(orig&current),
                       now_inside=len(orig-current),now_outside=len(current-orig))


if __name__=='__main__':
    parser=ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    parser.add_argument('measurements',type=Path)
    parser.add_argument('--version',default='app')
    parser.add_argument('--out',type=Path)
    args=parser.parse_args()
    rows=list(read(args.folder,args.version,args.measurements))
    out=args.out or args.measurements/'sensitivity'
    out.mkdir(parents=True,exist_ok=True)
    for name,data in [('styles',rows),('summary',list(summary(rows)))]:
        with (out/(name+'.tsv')).open('w') as f:
            w=csv.DictWriter(f,fieldnames=data[0],delimiter='\t',lineterminator='\n')
            w.writeheader()
            w.writerows(data)

"""Order and within-track contrast. Read only the listener study's generated tracks."""
import argparse
import csv
from collections import Counter
import hashlib
from itertools import groupby
import json
from pathlib import Path
from statistics import fmean

import numpy as np
import pyloudnorm as pyln
import soundfile as sf
from report import TRAITS, index

def shape(rows, arc):
    # Rebuild time solely from the ordering and durations, independent of start labels.
    part = [r for r in rows if r['section'] not in 'ioe']
    if not part:
        raise ValueError('Missing body')
    def energy(x):
        return (float(x['weight'])+.12*float(x['voices']))/int(x['bars'])
    mass=moment=elapsed=0.
    previous=None
    peaks=[]
    pairs=[]
    for r in part:
        t=float(r['seconds'])
        value=energy(r)
        if not (t>0 and value>=0):
            raise ValueError('Bad section')
        mass+=value*t
        moment+=value*t*(elapsed+t*.5)
        elapsed+=t
        if arc not in ('chorus','build'):
            continue
        if r['section']=='a':
            previous=value
        if r['section']==('b' if arc=='chorus' else 'd'):
            peaks.append(value)
            if previous is not None:
                pairs.append(value-previous)
                previous=None
    if mass<=0:
        raise ValueError('No activity')
    return (100*(moment/mass/elapsed-.5),fmean(pairs) if pairs else None,
            peaks[-1]-peaks[0] if len(peaks)>=2 else None)

def read_scores(folder,rules):
    result={k:{} for k in rules}
    with (folder/'probe.tsv').open() as f:
        for (k,seed),rows in groupby(csv.DictReader(f,delimiter='\t'),lambda r:(r['style'],int(r['seed']))):
            data=list(rows)
            if seed in result[k]:
                raise ValueError('Repeated starting point')
            values=shape(data,rules[k]['arc'])
            reverse=shape(data[::-1],rules[k]['arc'])
            if abs(values[0]+reverse[0])>1.e-8:
                raise ValueError('Order reversal control failed')
            result[k][seed]=values
    expected={975731+i*7919 for i in range(2000,2100)}
    if any(set(by_seed)!=expected for by_seed in result.values()):
        raise ValueError('Wrong sample or number of songs')
    return result

def audio(folder, rules):
    manifest=json.loads((folder/'private.json').read_text())
    clips={(k,g):[] for k in rules for g in ('base','candidate')}
    meter=pyln.Meter(48000)
    for r in manifest['clips']:
        if r['group']=='reference':
            continue
        p=folder/r['file']
        if (p.resolve().parent!=(folder/'zvuk').resolve() or
                hashlib.sha256(p.read_bytes()).hexdigest()!=r['sha256']):
            raise ValueError('Incorrect or changed recording')
        k,g=r['style'],r['group']
        delta=None
        at=float(r['offset'])
        if r['section'] in ('b','d','s') and 6.25<=at<=56-6.25:
            # One fixed six-second window either side, leaving 250 ms around the cue.
            n=48000
            x,rate=sf.read(p,start=round((at-6.25)*n),frames=int(n*12.5))
            if rate!=n or x.shape!=(int(n*12.5),2) or not np.isfinite(x).all():
                raise ValueError('Expected gapless stereo, 48 kHz')
            delta=meter.integrated_loudness(x[-6*n:])-meter.integrated_loudness(x[:6*n])
            if not np.isfinite(delta):
                raise ValueError('Silent level window')
        clips[k,g].append((r['seed'],r['section'],delta))
    if any(len(x)!=1 for x in clips.values()):
        raise ValueError('Incomplete study')
    pairs={}
    for k in rules:
        a,b=[clips[k,g][0] for g in ('base','candidate')]
        if a[0]!=b[0]:
            raise ValueError('Different starting points for the pair')
        pairs[k]=(a[1],b[1],a[2],b[2])
    return pairs

def summary(old,new,cues,rules):
    def fmt(x):
        return '' if x is None else round(x,5)
    for k,rule in rules.items():
        a,b,x,y=cues[k]
        row=dict(style=k,name=rule['name'],arc=rule['arc'],n=len(old[k]))
        for i,key in enumerate(('centre','verse_to_peak','first_to_last')):
            # Same subset and equal weight of each distinct piece on both sides.
            cases=[(old[k][s][i],new[k][s][i]) for s in old[k]
                   if old[k][s][i] is not None and new[k][s][i] is not None]
            row[key+'_n']=len(cases)
            for pos,v in enumerate(('v121','candidate')):
                values=[pair[pos] for pair in cases]
                row[key+'_mean_'+v]=fmt(fmean(values)) if cases else ''
                row[key+'_positive_'+v]=sum(t>1.e-8 for t in values) if cases else ''
        row.update(cue_v121=a,cue_candidate=b,lift_lu_v121=fmt(x),lift_lu_candidate=fmt(y),
                   matched_cue=int(a==b and x is not None and y is not None))
        yield row

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('baseline','candidate','study','out'):
        parser.add_argument(name,type=Path)
    args=parser.parse_args()
    rules=index(TRAITS)
    a,b=[read_scores(path,rules) for path in (args.baseline,args.candidate)]
    rows=list(summary(a,b,audio(args.study,rules),rules))
    if len(rows)!=150:
        raise ValueError('Missing styles')
    with args.out.open('w') as f:
        writer=csv.DictWriter(f,fieldnames=rows[0],delimiter='\t',lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    print(Counter(r['cue_candidate'] for r in rows if r['matched_cue']))

if __name__=='__main__':
    main()

"""One more offline mix trial on the six persistent losses and drum & bass.

No change to the tested RC or the public listening study. Read the six
development renders and TRAINING artists only when choosing adjustments.
"""
import argparse
from collections import defaultdict
from itertools import product
from pathlib import Path
import json
import re
import numpy as np
from calibration import AXES, calibrated
from references import LABELS, table, evaluate, read_samples
from measure import save
from report import index
from studio import response, fit, db


def develop(root,report,trial):
    primary=index(report/'recheck.tsv')
    todo=[k for k,r in primary.items() if r['pairs_closer']=='0' or k=='dnb']
    training=defaultdict(list)
    for r in table(root/'ref/acoustic.tsv'):
        if r['split']=='train':
            training[r['style']].append(r)
    grid=np.array(list(product(np.arange(-1.5,1.51,.5),np.arange(-1.5,2.01,.5),np.arange(-1.5,2.01,.5))))
    transfer=response(grid)
    source=(root/'rc/engine/data/studio.inc').read_text()
    proposals=[]
    labels=index(LABELS)
    for k in todo:
        if labels[k]['proxy'] in ('both','recording') or len(training[k])<6:
            raise ValueError('Insufficient training data')
        songs=[]
        for i in range(410,416):
            folder='rc-fresh' if i<412 else 'recheck/rc'
            seed=975731+7919*i
            sample=json.loads((root/folder/'audio'/f'{k}-{seed}.json').read_text())
            if sample['style']!=k or int(sample['seed'])!=seed:
                raise ValueError('Incorrect development song')
            songs.append(sample['features'])
        gains=fit(db(training[k]),db(songs),grid,transfer)
        proposals.append(dict(style=k,low=gains[0],mid=gains[1],air=gains[2],change=int(np.any(gains))))
        pattern=r'\{"'+re.escape(k)+r'", ([^}]+)\},'
        current=np.array([float(x.strip()[:-1]) for x in re.findall(pattern,source)[0].split(',')])
        updated='{"%s", %s},'%(k,', '.join(f'{v:.1f}f' for v in current+gains))
        source,n=re.subn(pattern,updated,source)
        if n!=1:
            raise ValueError('Duplicate entry')
    save(trial/'proposals.tsv',proposals)
    (trial/'studio.inc').write_text(source)


def assess(root,report,trial):
    proposals=index(trial/'proposals.tsv')
    labels={k for k,r in proposals.items() if int(r['change'])}
    convert,matrices,_,_=evaluate(index(LABELS),'acoustic',read_samples(root/'ref','acoustic',set()),True)
    versions={}
    for name in ('base','rc','trial'):
        folder=trial/name
        lengths={}
        for r in table(folder/'probe.tsv'):
            if r['style'] in labels:
                lengths[r['style'],int(r['seed'])]=int(float(r['start'])+float(r['seconds']))
        versions[name]={}
        for k in labels:
            samples=[]
            for i in range(416,420):
                seed=975731+7919*i
                record=json.loads((folder/'audio'/f'{k}-{seed}.json').read_text())
                if (record['style']!=k or int(record['seed'])!=seed or record['seconds']!=lengths[k,seed]):
                    raise ValueError('Invalid follow-up render')
                samples.append(record['features'])
            versions[name][k]=convert(samples)
    output=[]
    for k,proposal in proposals.items():
        row=dict(proposal)
        if k not in labels:
            row.update(decision='unchanged')
            output.append(row)
            continue
        train,test=matrices['train'][k],matrices['test'][k]
        for field,dims in {'total':list(range(train.shape[1])),**AXES}.items():
            values=[]
            for i in (0,2):
                previous,candidate,variant=[versions[version][k][i:i+2,dims] for version in ('base','rc','trial')]
                ab,_=calibrated(train[:,dims],test[:,dims],previous,candidate)
                bc,_=calibrated(train[:,dims],test[:,dims],candidate,variant)
                values.append([*ab,bc[1]])
            if field=='total':
                row['closer_than_rc']=sum(int(t<r) for b,r,t in values)
                row['closer_than_base']=sum(int(t<b) for b,r,t in values)
            for name,value in zip(('base','rc','trial'),np.mean(values,axis=0)):
                row[field+'_'+name]=round(float(value),5)
        row['decision']='listen' if row['closer_than_rc']==2 and row['production_trial']<row['production_rc'] else 'hold'
        output.append(row)
    fields=dict.fromkeys(k for row in output for k in row if k!='decision')
    save(report/'refine.tsv',[{**fields,**row} for row in output])
    for r in output:
        print(r['style'],r['decision'],r.get('total_rc'),r.get('total_trial'))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('action',choices=['develop','assess'])
    for key in ('root','report','trial'):
        p.add_argument(key,type=Path)
    a=p.parse_args()
    (develop if a.action=='develop' else assess)(a.root,a.report,a.trial)

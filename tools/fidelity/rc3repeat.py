"""Fresh diagnostic pass on the three revised solos. No model selection or listening inference."""
import json
from pathlib import Path
import sys
import numpy as np
from calibration import AXES, calibrated
from inputs import fileset
from references import LABELS, table, evaluate, read_samples
from measure import save
from report import index

STYLES = ('videogamemusic','chiptune','flamenco')
SEEDS = [str(975731 + 7919*i) for i in range(2500,2512)]


def collect(folder):
    lengths = {}
    for row in table(folder/'probe.tsv'):
        if row['style'] in STYLES:
            lengths[row['style'],row['seed']] = int(float(row['start'])+float(row['seconds']))
    if set(lengths)!={(k,s) for k in STYLES for s in SEEDS}:
        raise ValueError('Different score inputs')
    found = {}
    for file in sorted((folder/'audio').glob('*.json')):
        item=json.loads(file.read_text())
        key=item['style'],str(item['seed'])
        if lengths.pop(key,None)!=item['seconds'] or not np.isfinite(list(item['features'].values())).all():
            raise ValueError('Wrong seed, length, duplicate recording or missing descriptors')
        found[key]=item['features']
    if lengths:
        raise ValueError('Missing follow-up recordings')
    return {k:[found[k,s] for s in SEEDS] for k in STYLES}


def study(root,ref,original,out):
    old = json.loads((original/'calibration.json').read_text())['artifacts']
    if fileset(ref,[ref/f for f in ('artists.tsv','counts.tsv','acoustic.tsv')])!=old['reference']:
        raise ValueError('Different references')
    project,matrix,_,_=evaluate(index(LABELS),'acoustic',read_samples(ref,'acoustic',set()),True)
    versions=[collect(root/key) for key in ('app','nextapp')]
    rows,pairs=[],[]
    for k in STYLES:
        a,b=[project(v[k]) for v in versions]
        train,test=matrix['train'][k],matrix['test'][k]
        row=dict(style=k)
        for label,dims in {'relative':list(range(train.shape[1])), **AXES}.items():
            values=[]
            for i in range(0,len(SEEDS),2):
                v,limit=calibrated(train[:,dims],test[:,dims],a[i:i+2,dims],b[i:i+2,dims])
                values.append(v)
                if label=='relative':
                    pairs.append(dict(style=k,seed1=SEEDS[i],seed2=SEEDS[i+1],rc2=v[0],rc3=v[1]))
            row[label+'_rc2'],row[label+'_rc3']=np.round(np.mean(values,axis=0),5)
            row[label+'_p95']=limit
            row[label+'_closer']=sum(y<x for x,y in values)
        print(k,row['relative_rc2'],row['relative_rc3'],row['relative_closer'])
        rows.append(row)
    out.mkdir(exist_ok=True,parents=True)
    save(out/'audio.tsv',rows)
    save(out/'pairs.tsv',pairs)
    files=[f for name in ('app','nextapp') for f in
           [root/name/'probe.tsv',*(root/name/'audio').glob('*.json')]]
    (out/'inputs.json').write_text(json.dumps(dict(reference=old['reference'],input=fileset(root,files)),indent=2)+'\n')


if __name__=='__main__':
    study(*map(Path,sys.argv[1:]))

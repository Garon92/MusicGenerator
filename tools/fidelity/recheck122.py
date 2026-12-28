"""Follow-up for the acoustic declines. Two new pairs, reported separately."""
from collections import defaultdict
import argparse
from pathlib import Path
import json
import numpy as np
from audio import DESCRIPTORS
from calibration import AXES, calibrated
from inputs import fileset
from references import LABELS, evaluate, read_samples, table
from report import index
from measure import save


def samples(folder,labels,start=412):
    required={str(975731+7919*i) for i in range(start,start+4)}
    lengths={}
    for row in table(folder/'probe.tsv'):
        if row['style'] in labels:
            lengths[row['style'],row['seed']]=int(float(row['start'])+float(row['seconds']))
    if set(lengths)!={(k,s) for k in labels for s in required}:
        raise ValueError('Incorrect score inputs')
    found=defaultdict(dict)
    for file in sorted((folder/'audio').glob('*.json')):
        item=json.loads(file.read_text())
        key=item['style'],str(item['seed'])
        if lengths.pop(key,None)!=item['seconds'] or item['seconds'] < 1:
            raise ValueError('Wrong seed, length or duplicate recording')
        f=item['features']
        if (set(f)!=set(DESCRIPTORS)|{'low','middle_low','middle_high','high'}
                or not np.isfinite(list(f.values())).all()):
            raise ValueError('Missing or non-finite descriptors')
        found[key[0]][key[1]]=item['features']
    if lengths:
        raise ValueError('Missing follow-up recordings')
    return {k:[part[s] for s in sorted(required,key=int)] for k,part in found.items()}


def recheck(root,measure,version='rc',start=412):
    first=index(measure/'calibration.tsv')
    regressions={k for k,r in first.items() if r['relative_new'] and float(r['relative_new'])>=float(r['relative_old'])}
    labels=regressions|{'techno','jungle'}
    refs=root/'ref'
    calibration=json.loads((measure/'calibration.json').read_text())
    info=calibration['artifacts']
    profile=calibration.get('profile','legacy17')
    if profile not in ('legacy17','comparable16'):
        raise ValueError('Unknown acoustic profile')
    if fileset(refs,[refs/f for f in ('artists.tsv','counts.tsv','acoustic.tsv')])!=info['reference']:
        raise ValueError('Different reference sets')
    recorded=read_samples(refs,'acoustic',set())
    convert,matrices,_,_=evaluate(index(LABELS),'acoustic',recorded,True,
                                 omit_pulse=profile=='comparable16')
    versions=[]
    inputs=[]
    for name,key in [('base','old'),(version,'new')]:
        run=root/name
        if fileset(run,[run/'mgen',run/'probe',*(run/'app/src/main/assets/bank').glob('*.mgi')])!=info[key+'_renderer']:
            raise ValueError('Different renderer')
        d=root/'recheck'/name
        versions.append(samples(d,labels,start))
        inputs.extend([d/'probe.tsv',*(d/'audio').glob('*.json')])
    output=[]
    for k in sorted(labels):
        before,after=(convert(v[k]) for v in versions)
        train,test=matrices['train'][k],matrices['test'][k]
        row=dict(style=k,name=first[k]['name'],group='decline' if k in regressions else 'control',
                 initial_old=first[k]['relative_old'],initial_new=first[k]['relative_new'])
        for axis,dims in {'relative':list(range(train.shape[1])),**AXES}.items():
            values=[]
            for i in (0,2):
                value,limit=calibrated(train[:,dims],test[:,dims],before[i:i+2,dims],after[i:i+2,dims])
                if abs(float(first[k][axis+'_p95'])-limit)>1e-5:
                    raise ValueError('Changed calibration')
                values.append(value)
            if axis=='relative':
                for i,(old,new) in enumerate(values):
                    row[f'pair{i+1}_old']=old
                    row[f'pair{i+1}_new']=new
                row['pairs_closer']=sum(int(new<old) for old,new in values)
            row[axis+'_old'],row[axis+'_new']=np.round(np.mean(values,axis=0),5)
        output.append(row)
    save(measure/'recheck.tsv',output)
    (measure/'recheck.sha256').write_text(fileset(root/'recheck',inputs)+'\n')
    print('Initial declines',len(regressions))
    print('Farther on both follow-up pairs', [r['style'] for r in output if r['pairs_closer']==0])
    print('Closer on both follow-up pairs', [r['style'] for r in output if r['pairs_closer']==2])


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root',type=Path)
    parser.add_argument('measure',type=Path)
    parser.add_argument('--version',default='rc')
    parser.add_argument('--start',type=int,default=412)
    recheck(**vars(parser.parse_args()))

"""Combine frozen automatic measurements with actual listening answers, if any."""
import argparse
from collections import Counter
import csv
import json
from pathlib import Path
import sys
from report import TRAITS, digest, index
from inputs import fileset
from verify122 import evidence, measurement_digest

sys.path.insert(0,str(Path(__file__).parent/'panel'))
from evaluate import FIELDS, WEIGHTS, evaluate, load_studies, read_answers
from seal import build


def audit(root,measurements,registries,responses,out,version='rc'):
    calibration=json.loads((measurements/'calibration.json').read_text())
    original=json.loads((measurements/'legacy17/calibration.json').read_text())
    if (calibration.get('profile')!='comparable16' or original.get('profile')!='legacy17'
            or original['artifacts']!=calibration['artifacts']):
        raise ValueError('Missing paired acoustic checks')
    rows=index(measurements/'calibration.tsv')
    if set(rows)!=set(index(TRAITS)):
        raise ValueError('Missing styles')
    if digest()!=calibration['artifacts']['engine']:
        raise ValueError('This engine has changed')
    if measurement_digest()!=calibration['artifacts']['measurement']:
        raise ValueError('The measurement code has changed')
    recordings=load_studies(registries)
    provenance=json.loads(registries[0].read_text())['builds']
    for group,key,name in [('base','old','base'),('candidate','new',version)]:
        run=root/name
        if provenance[group]!=build(run):
            raise ValueError('The participants heard a different build')
        files=[run/'mgen',run/'probe',*(run/'app/src/main/assets/bank').glob('*.mgi')]
        if fileset(run,files)!=calibration['artifacts'][key+'_renderer']:
            raise ValueError('Incompatible measurement and listening datasets')
    for item in recordings:
        if item['group']!='reference':
            if any(item['seed'] in {975731+7919*i for i in indices}
                   for indices in (range(100),range(410,450))):
                raise ValueError('Reused a score probe in the listening study')
    ballots=read_answers(responses)
    summary=evaluate(recordings,list(index(TRAITS).values()),ballots)
    table=[]
    for k,r in rows.items():
        state=summary[k]
        entry=dict(style=k,name=r['name'])
        for group in ('base','candidate','reference'):
            a=state[group] or {}
            entry[group+'_votes']=a.get('n',0)
            entry[group+'_rated']=a.get('rated',0)
            entry[group+'_sources']=json.dumps(a['sources'],separators=(',',':')) if a else ''
            entry[group+'_correct']=a.get('correct',0)
            entry[group+'_balanced_recognition']=a.get('balanced_recognition')
            entry[group+'_examples']=a.get('clips',0)
            entry[group+'_recognition']=a.get('recognition')
            entry[group+'_score']=a.get('score')
        marks=state['candidate'] or {}
        entry['candidate_balanced_score']=marks.get('balanced_score')
        for prefix in ('','balanced_'):
            entry.update({prefix+key:marks.get(prefix+'ratings',{}).get(key) for key in FIELDS})
        entry['status']=state['status']
        table.append(entry)
    out.mkdir(parents=True,exist_ok=True)
    with (out/'listening.tsv').open('w',encoding='utf-8') as f:
        writer=csv.DictWriter(f,fieldnames=table[0],delimiter='\t',lineterminator='\n')
        writer.writeheader()
        writer.writerows(table)
    states=Counter(r['status'] for r in table)
    result={'engine':calibration['artifacts']['engine'],'previous_rules':(calibration['previous_rules']['passed']
            and original['previous_rules']['passed']),
            'weights':dict(zip(FIELDS,WEIGHTS)),'styles':len(table),'status':dict(states),
            'fresh_decline_over_3':[k for k,r in rows.items() if float(r['fresh_new'])-float(r['fresh_old']) < -3],
            'candidate_votes':sum(r['candidate_votes'] for r in table),
            'reference_votes':sum(r['reference_votes'] for r in table),
            'candidate_rated':sum(r['candidate_rated'] for r in table),
            'reference_rated':sum(r['reference_rated'] for r in table)}
    result['evidence']=evidence(measurements,out)
    result['all_observed']=result['previous_rules'] and len(table)==150 and states['observed_target']==150
    (out/'status.json').write_text(json.dumps(result,indent=2,allow_nan=False)+'\n')
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root',required=True,type=Path)
    p.add_argument('--version',default='rc')
    p.add_argument('--measurements',required=True,type=Path)
    p.add_argument('--clips',required=True,type=Path,nargs='+')
    p.add_argument('--answers',type=Path,nargs='*',default=[])
    p.add_argument('--out',required=True,type=Path)
    p.add_argument('--require',action='store_true',help='Exit nonzero if any style is unconfirmed')
    a=p.parse_args()
    state=audit(a.root,a.measurements,a.clips,a.answers,a.out,a.version)
    print(json.dumps(state,indent=2))
    if a.require and not state['all_observed']:
        raise SystemExit('Missing evidence or failed criteria. No release.')

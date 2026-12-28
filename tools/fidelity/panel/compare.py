"""Generate a private, labelled A/B player. Never include it in the blind study."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
from write_page import HERE, ROOT
from evaluate import WEIGHTS
import areas


def index(path,count=150):
    with path.open(encoding='utf-8-sig') as f:
        rows=list(csv.DictReader(f,delimiter='\t'))
        result={r['style']:r for r in rows}
        if len(result)!=len(rows) or len(result)!=count:
            raise ValueError(f'Incomplete results: {path}')
        return result


def page(folder,results):
    if (ROOT/'docs').resolve() in (folder.resolve(),*folder.resolve().parents):
        raise ValueError('This answer key is for local use only')
    labels=index(HERE.parent/'traits.tsv')
    ear=index(results/'performance.tsv')
    votes=index(results/'listening.tsv')
    study=index(results/'replication/scores.tsv')
    mixes=index(results/'blends/styles.tsv')
    hearing=[]
    scores=index(results/'calibration.tsv')
    rhythm=index(results/'rhythm.tsv',45)
    repeat={}
    if (results/'replication/audio.tsv').is_file():
        with (results/'replication/audio.tsv').open(encoding='utf-8-sig') as f:
            repeat={r['style']:r for r in csv.DictReader(f,delimiter='\t')}
    data=json.loads((folder/'private.json').read_text())
    signals=('anchorPct','leadPct','semitonePct','returnPct','variedPct','riffVariedPct',
             'partLift','forms','flute','whistle')
    rows=[]
    for k,item in labels.items():
        score=scores[k]
        heard=ear[k]
        signals_by_style={key:[heard[key+'_121'],heard[key+'_122']] for key in signals}
        audit=list(areas.rows(k,score,heard,votes[k]))
        hearing.extend(audit)
        rows.append(dict(style=k,areas=audit,study=study[k],mix=mixes[k],status=votes[k]['status'],name=item['name'],family=item['family'],core=item['core'],
                         avoid=item['avoid'],contrast=item['contrast'],arc=item['development'],
                         anchor=heard['anchor'],neighbor=labels[item['neighbor']]['name'],
                         scores=score,signals=signals_by_style,rhythm=rhythm.get(k),repeat=repeat.get(k)))
    areas.write(results,hearing)
    mapping={r['style']:r for r in rows}
    seeds={}
    for clip in data['clips']:
        if clip['group'] not in ('base','candidate'):
            continue
        name=clip['file']
        if hashlib.sha256((folder/name).read_bytes()).hexdigest()!=clip['sha256']:
            raise ValueError('Unexpected sound '+name)
        mapping[clip['style']][clip['group']]=[name,clip['offset']]
        seeds[clip['style']]=clip['seed']
    if any('base' not in r or 'candidate' not in r for r in rows):
        raise ValueError('Missing A/B pair')
    if (folder/'trial.json').is_file() and (results/'refine.tsv').is_file():
        with (results/'refine.tsv').open(encoding='utf-8-sig') as f:
            checks={r['style']:r for r in csv.DictReader(f,delimiter='\t')}
        for clip in json.loads((folder/'trial.json').read_text()):
            k=clip['style']
            if (clip['seed']!=seeds[k] or clip['file']!='trial/'+k+'.mp3'
                    or hashlib.sha256((folder/clip['file']).read_bytes()).hexdigest()!=clip['sha256']):
                raise ValueError('Different trial recording')
            mapping[k]['trial']=[clip['file'],clip['offset']]
            mapping[k]['test']=checks[k]
    output=(HERE/'compare.html').read_text()
    raw=json.dumps(rows,ensure_ascii=False,separators=(',',':')).replace('<','\\u003c')
    output=output.replace('__ROWS__',raw).replace('__WEIGHTS__',' / '.join(map(str,WEIGHTS)))
    (folder/'porovnani.html').write_text(output,encoding='utf-8')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('folder',type=Path)
    p.add_argument('--results',type=Path,default=ROOT/'docs/fidelity/122-rc4')
    args=p.parse_args()
    page(args.folder,args.results)

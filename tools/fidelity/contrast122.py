"""Reproduce the two-style RC4 follow-up from frozen renders, without audio downloads.

Each input version is a folder with mgen, probe and app/src/main/assets/bank.
recordings/<version>-<start> contains probe.tsv, audio/*.json and a two-line
hash file (SHA-256 of mgen, then probe). The comparison never creates ratings.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
from statistics import median, fmean

import numpy as np
from audio import DESCRIPTORS
from calibration import AXES, calibrated
from inputs import fileset
from measure import save
from references import LABELS, evaluate, read_samples, table
from report import index

STYLES = ('flamenco', 'popballad')
FIELDS = (*DESCRIPTORS,'low','middle_low','middle_high','high')


def extract(root, build, start, count):
    if start < 0 or count < 2 or count % 2:
        raise ValueError('Expected complete pairs')
    folder = root/'recordings'/f'{build}-{start}'
    renderer = root/build
    names = [renderer/k for k in ('mgen','probe')]
    if (folder/'hash').read_text().splitlines() != [hashlib.sha256(p.read_bytes()).hexdigest() for p in names]:
        raise ValueError('Wrong generator for measured audio')
    seeds = [975731 + 7919 * i for i in range(start,start+count)]
    lengths = {}
    for row in table(folder/'probe.tsv'):
        if row['style'] in STYLES:
            key = row['style'],int(row['seed'])
            begin, duration = float(row['start']), float(row['seconds'])
            # The probe writes rounded timestamps. Require contiguous sections
            # before truncating only the final end time as in audio.py.
            if (not math.isclose(begin,lengths.get(key,0.),abs_tol=1e-5)
                    or not math.isfinite(begin+duration) or duration<=0):
                raise ValueError('Incomplete or repeated score sections')
            lengths[key] = begin+duration
    needed = {(k,s) for k in STYLES for s in seeds}
    if set(lengths) != needed:
        raise ValueError('Wrong input batch')
    data = {}
    files = sorted((folder/'audio').glob('*.json'))
    for path in files:
        r = json.loads(path.read_text())
        if not isinstance(r,dict) or not {'style','seed','seconds','features'} <= r.keys() or not isinstance(r['style'],str):
            raise ValueError('Malformed recording')
        # audio.py keeps the seed as the decimal string read from probe.tsv.
        if type(r['seed']) not in (int,str) or str(int(r['seed'])) != str(r['seed']):
            raise ValueError('Malformed seed')
        key = r['style'], int(r['seed'])
        if (key not in needed or
            path.name != f'{key[0]}-{key[1]}.json' or type(r['seconds']) is not int or
            r['seconds'] != int(lengths[key]) or
            r['seconds'] <= 0):
            raise ValueError('Unexpected recording or duration')
        needed.remove(key)
        features = r['features']
        if (not isinstance(features,dict) or set(features) != set(FIELDS) or
                any(type(v) not in (int,float) or not math.isfinite(v) for v in features.values())
                or features['tempo']<=0):
            raise ValueError('Invalid features')
        data[key] = r['features']
    if needed:
        raise ValueError('Missing paired observation')
    renderer_hash = fileset(renderer,[*names,*(renderer/'app/src/main/assets/bank').glob('*.mgi')])
    observations = fileset(folder,[folder/'probe.tsv',*files])
    return {k:[data[k,s] for s in seeds] for k in STYLES}, dict(renderer=renderer_hash,observations=observations)


def score(train,test,versions,limits):
    base_shape = versions['base'].shape
    if (not base_shape[0] or base_shape[0]%2 or
            any(x.shape!=base_shape or not np.isfinite(x).all() for x in versions.values())):
        raise ValueError('Expected matching complete pairs')
    details = []
    for metric, dims in {'relative': list(range(train.shape[1])), **AXES}.items():
        for i in range(0,len(versions['base']),2):
            base = versions['base'][i:i+2,dims]
            row = dict(axis=metric, pair=1+i//2)
            for name,x in versions.items():
                values,p95 = calibrated(train[:,dims], test[:,dims], base, x[i:i+2,dims])
                limit = float(limits[metric+'_p95'])
                if not math.isfinite(limit) or not math.isfinite(p95) or abs(limit-p95)>1e-5:
                    raise ValueError('Changed artist calibration')
                row[name] = values[1]
            details.append(row)
    return details


def run(root,measure,out,versions,start,count):
    reserved = {'axis','style','profile','descriptor','pair','train'}
    if (len(versions)<2 or versions[0]!='base' or len(versions)!=len(set(versions))
            or any(v in reserved or v.endswith('_closer') or v=='..' or not v or Path(v).name!=v for v in versions)):
        raise ValueError('Expected base first, then different candidate labels')
    refs = root/'ref'
    reference = fileset(refs,[refs/name for name in ('acoustic.tsv','artists.tsv','counts.tsv')])
    profiles,meta,summary,detail,medians = {},{},{},[],[]
    for name in versions:
        profiles[name],meta[name] = extract(root,name,start,count)
    artists = read_samples(refs,'acoustic',set())
    for k in STYLES:
        for field in FIELDS:
            row=dict(style=k,descriptor=field,
                     train=round(median(float(r[field]) for r in artists[k]['train']),6))
            for name in versions:
                row[name]=round(median(r[field] for r in profiles[name][k]),6)
            medians.append(row)
    for profile,folder in [('comparable16',measure),('legacy17',measure/'legacy17')]:
        frozen = json.loads((folder/'calibration.json').read_text())
        if (frozen['profile']!=profile or reference!=frozen['artifacts']['reference'] or
                meta['base']['renderer']!=frozen['artifacts']['new_renderer']):
            raise ValueError('Mismatched reference or baseline')
        limits = index(folder/'calibration.tsv')
        convert,sets,_,_ = evaluate(index(LABELS),'acoustic',artists,True,omit_pulse=profile=='comparable16')
        for k in STYLES:
            rows=score(sets['train'][k],sets['test'][k],{n:convert(p[k]) for n,p in profiles.items()},limits[k])
            for row in rows:
                detail.append(dict(profile=profile,style=k,**row))
            for axis in ['relative',*AXES]:
                group=[r for r in rows if r['axis']==axis]
                means={n:round(fmean(r[n] for r in group),5) for n in versions}
                wins={n+'_closer':sum(r[n]<r['base'] for r in group) for n in versions[1:]}
                summary[profile,k,axis]=dict(profile=profile,style=k,axis=axis,**means,**wins)
    out.mkdir(parents=True,exist_ok=True)
    save(out/'descriptors.tsv',medians)
    save(out/'pairs.tsv',detail)
    save(out/'distance.tsv',list(summary.values()))
    status = dict(reference=reference,start=start,count=count,artifacts=meta)
    (out/'inputs.json').write_text(json.dumps(status,indent=2)+'\n')
    for r in summary.values():
        if r['axis']=='relative':
            print(*r.values())


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('root','measure','out'):
        p.add_argument(name,type=Path)
    p.add_argument('--versions',nargs='+',default=['base','trial','second'])
    p.add_argument('--start',type=int,default=14840)
    p.add_argument('--count',type=int,default=8)
    run(**vars(p.parse_args()))

"""Add optional LOCAL mix previews to an existing sealed, level-matched A/B player."""
import argparse
import csv
from hashlib import sha256
import json
from pathlib import Path
import numpy as np
import pyloudnorm as pyln
import soundfile as sf
from clips import RATE,excerpt
from seal import build


def match(x,target,path):
    meter=pyln.Meter(RATE)
    x[:480]*=np.linspace(0,1,480)[:,None]
    x[-12000:]*=np.linspace(1,0,12000)[:,None]
    gain=10**((target-meter.integrated_loudness(x))/20)
    for _ in range(3):
        sf.write(path,x*gain,RATE,format='MP3',bitrate_mode='CONSTANT',compression_level=.55)
        audio,sr=sf.read(path)
        peak=float(np.max(np.abs(audio)))
        level=float(meter.integrated_loudness(audio))
        if sr!=RATE or audio.shape!=x.shape or not np.isfinite(level) or peak>=.985:
            raise ValueError(f'Unsafe or truncated preview: {path}')
        if abs(level-target)<.08:
            return dict(lufs=level,peak=peak)
        gain*=10**((target-level)/20)
    raise ValueError('Could not match loudness')


def main(root,folder):
    rc=root/'rc'
    trial=root/'refine'
    manifest=json.loads((folder/'private.json').read_text())
    if build(rc)!=manifest['builds']['candidate']:
        raise ValueError('Different study')
    with (trial/'proposals.tsv').open() as f:
        labels={r['style'] for r in csv.DictReader(f,delimiter='\t') if int(r['change'])}
    (folder/'trial').mkdir(exist_ok=True)
    records=[]
    for row in manifest['clips']:
        k=row['style']
        if row['group']!='candidate' or k not in labels:
            continue
        x,meta=excerpt(trial/'trial/build/mgen',rc/'app/src/main/assets/bank',k,row['seed'])
        if meta['offset']!=row['offset'] or meta['section']!=row['section']:
            raise ValueError('Changed arrangement')
        name='trial/'+k+'.mp3'
        level=match(x,row['lufs'],folder/name)
        records.append(dict(style=k,file=name,**meta,**level,sha256=sha256((folder/name).read_bytes()).hexdigest()))
        print(k,'delta LU',round(level['lufs']-row['lufs'],4),flush=True)
    if len(records)!=len(labels):
        raise ValueError('Incomplete preview')
    (folder/'trial.json').write_text(json.dumps(records,indent=2)+'\n')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path)
    p.add_argument('folder',type=Path)
    a=p.parse_args()
    main(a.root,a.folder)

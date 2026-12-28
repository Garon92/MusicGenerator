"""Generate blind listening clips from two local generator builds.

Input for 'reference' is optional. Only supply excerpts cleared for local
listening by the owner. Nothing leaves the machine.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import json
from pathlib import Path
import secrets
import subprocess
import tempfile

import numpy as np
import pyloudnorm as pyln
import soundfile as sf
from seal import (check_media, digest_json, instruments, references_for, render_record,
                  render_tools, round_seed, sha)

RATE = 48000
SECONDS = 56
LENGTH = RATE*SECONDS
TRAITS = Path(__file__).resolve().parents[1]/'traits.tsv'


def excerpt(program, bank, style, seed):
    with tempfile.TemporaryDirectory() as work:
        wav, log = Path(work)/'piece.wav', Path(work)/'events.tsv'
        seconds = 108
        for _ in range(4):
            subprocess.run([program, '--bank', bank, '--styles', style, '--seed', str(seed),
                            '--sec',str(seconds),'--events',log,'--out',wav], capture_output=True, check=True)
            with log.open() as f:
                bars = [r for r in csv.reader(f,delimiter='\t') if r[0]=='bar']
            end = min((float(r[1]) for r in bars if r[2]!='0'),default=np.inf)
            parts = [(float(r[1]),r[3]) for r in bars if r[2]=='0' and r[4]=='0']
            # Select by role in the form, never by the render's score.
            desired = 'dbs' if style in ('dnb','techno','hardstyle','dubstep','jungle','psytrance','bigroom') else 'bds'
            cue = next(((at,c) for c in desired for at,x in parts if x==c and at>=13), None)
            if cue is None and np.isinf(end) and seconds < 200:
                seconds += 100
                continue
            at,c = cue or next(((a,x) for a,x in parts if a>=22), (0,'i'))
            first = max(0, min(at-22, end-SECONDS-.02))
            if first+SECONDS > seconds:
                seconds = int(first+SECONDS)+3
                continue
            if end < first+SECONDS:
                raise ValueError(f'Short piece {style}')
            clip,sr=sf.read(wav,start=round(first*RATE),frames=LENGTH)
            if sr!=RATE or clip.shape!=(LENGTH,2) or not np.isfinite(clip).all():
                raise ValueError(f'Bad audio {style}')
            return clip,dict(seed=seed,at=first,section=c,offset=round(at-first,3))
    raise RuntimeError(style)


def encode(items, out):
    # Constant gain throughout the clip. Verify the decoded MP3 too.
    meter=pyln.Meter(RATE)
    def level(x):
        db=meter.integrated_loudness(x)
        if not np.isfinite(db):
            raise ValueError('Silent clip')
        return float(db)
    for x,_ in items:
        x[:480]*=np.linspace(0,1,480)[:,None]
        x[-12000:]*=np.linspace(1,0,12000)[:,None]
        x*=10**((-18-level(x))/20)
    g=min(1.,.80/max(np.max(np.abs(x)) for x,_ in items))
    for _ in range(4):
        for x,m in items:
            p=out/m['file']
            sf.write(p,x*g,RATE,format='MP3',bitrate_mode='CONSTANT',compression_level=.55)
            # Bind the MP3 that passed decoding. A later worker or file
            # change must not substitute a different recording at seal.
            m.update(sha256=sha(p),bytes=p.stat().st_size)
            decoded,sr=sf.read(p)
            if sr!=RATE or decoded.shape!=x.shape:
                raise ValueError('Encoding truncated '+str(p))
            m.update(lufs=level(decoded),peak=float(np.max(np.abs(decoded))))
        peak=max(m['peak'] for x,m in items)
        target=min(m['lufs'] for x,m in items)
        if peak<.985 and max(m['lufs'] for x,m in items)-target <= .2:
            return [m for x,m in items]
        g*=min(1,.94/peak)
        for x,m in items:
            x*=10**((target-m['lufs'])/20)
    raise ValueError('Could not match levels')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--base',required=True,type=Path)
    p.add_argument('--bank',required=True,type=Path)
    p.add_argument('--cache',required=True,type=Path)
    p.add_argument('--candidate',type=Path)
    p.add_argument('--candidate-bank',type=Path,default=Path('app/src/main/assets/bank'))
    p.add_argument('--out',type=Path)
    p.add_argument('--references',type=Path,help='Optional local 48 kHz stereo WAV excerpts by style ID')
    p.add_argument('--round',type=int,default=0)
    p.add_argument('--jobs',type=int,default=2)
    a=p.parse_args()
    if a.candidate and not a.out:
        p.error('supply --out with --candidate')
    if a.round<0:
        p.error('supply a non-negative --round')
    generate(a)


def generate(a):
    def inputs():
        meta=dict(base=instruments(a.base,a.bank),**render_tools())
        if a.candidate:
            meta['candidate']=instruments(a.candidate,a.candidate_bank)
            if meta['candidate']==meta['base']:
                raise ValueError('Matched builds')
        return meta

    before=inputs()
    with TRAITS.open(encoding='utf-8-sig') as f:
        labels=[r['style'] for r in csv.DictReader(f,delimiter='\t')]
    plan=references_for(a.references,labels,a.round) if a.candidate else {}
    cache_key=digest_json({k:v for k,v in before.items() if k!='candidate'})
    cache=a.cache/cache_key/str(a.round)
    cache.mkdir(parents=True,exist_ok=True)
    if a.candidate:
        (a.out/'zvuk').mkdir(parents=True,exist_ok=False)

    def render(style):
        seed=round_seed(style,a.round)
        saved=cache/(style+'.npz')
        origin=digest_json([cache_key,style,a.round])
        if not saved.exists():
            x,meta=excerpt(a.base,a.bank,style,seed)
            saved=Path(work)/saved.name
            np.savez(saved,audio=x.astype(np.float32),meta=json.dumps(meta),origin=origin)
        if not a.candidate:
            return []
        def item(x,meta,group):
            identifier=secrets.token_hex(12)
            return x,dict(id=identifier,file='zvuk/'+identifier+'.mp3',style=style,group=group,**meta)
        with np.load(saved,allow_pickle=False) as base:
            meta=json.loads(str(base['meta']))
            if str(base['origin'])!=origin or meta.get('seed')!=seed:
                raise ValueError('Base cache does not match render inputs')
            items=[item(base['audio'].astype(float),meta,'base')]
        items.append(item(*excerpt(a.candidate,a.candidate_bank,style,seed),'candidate'))
        if style in plan:
            wav,info=plan[style]
            x,sr=sf.read(wav,frames=LENGTH)
            if sr!=RATE or x.shape!=(LENGTH,2):
                raise ValueError('Expected stereo 48 kHz, at least 56s for '+style)
            items.append(item(x,info,'reference'))
        return encode(items,a.out)

    # Incomplete renders must not populate the cache under the fingerprint
    # of a build that changed during processing, even on a base-only run.
    clips=[]
    with tempfile.TemporaryDirectory(dir=cache) as work:
        with ThreadPoolExecutor(a.jobs) as pool:
            for i,group in enumerate(pool.map(render,labels)):
                clips.extend(group)
                print(i+1,labels[i],flush=True)
        if a.candidate:
            check_media(a.out,clips,required=True)
            if references_for(a.references,labels,a.round)!=plan:
                raise ValueError('Reference selection changed during render')
        if inputs()!=before:
            raise ValueError('Build, bank or renderer changed during render')
        for path in Path(work).glob('*.npz'):
            path.replace(cache/path.name)
    if a.candidate:
        secrets.SystemRandom().shuffle(clips)
        record=render_record(before,clips,a.round)
        (a.out/'clips.json').write_text(json.dumps(clips,indent=2,allow_nan=False)+'\n')
        (a.out/'render.json').write_text(json.dumps(record,indent=2)+'\n')


if __name__=='__main__':
    main()

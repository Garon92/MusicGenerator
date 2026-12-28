"""Offline five-position diagnostic. Call beside mixtures/build.py or set --builder."""
import argparse
import csv
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
for key in ('OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','VECLIB_MAXIMUM_THREADS','OMP_NUM_THREADS'):
    os.environ[key]='1'

import numpy as np
import soundfile as sf

REPEATS = 5
RATE = 48000


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def one_loader(build, work):
    # Same prebuilt engine, one loader for the bank instead of mgen's six.
    src=(build/'engine/tools/mgen.cpp').read_text()
    fragment='Engine e(read, sr, a.count("seed") ? std::stoull(a["seed"]) : 1, 6);'
    if src.count(fragment)!=1:
        raise ValueError('Unknown mgen bank loader setup')
    path=work/'mgen.cpp'
    src=src.replace(fragment,fragment.replace(', 6);',', 1);'))
    # Stop reading only once the full selected window has passed. Neither
    # Composer, Engine, output sample rate nor the bank is altered.
    start="    e.onBar = [&](const BarOut& b, int64_t at) {"
    stop="        peakVoices = std::max(peakVoices, e.voicesPlaying());"
    if src.count(start)!=1 or src.count(stop)!=1:
        raise ValueError('Unexpected CLI render loop')
    src=src.replace(start, '    int64_t clipEnd = 0;\n'+start+"""
        if (!clipEnd && b.info.piece == 0 && b.info.bar == 0 &&
            (b.info.section == 'b' || b.info.section == 'd') && at >= 13LL*sr)
            clipEnd = at + 13LL*sr;""")
    src=src.replace(stop, stop+"""
        if (clipEnd && f >= (size_t)clipEnd) { x.resize(2*f); break; }""")
    path.write_text(src)
    exe=work/'mgen'
    subprocess.run([os.environ.get('CXX','c++'),'-std=c++20','-O3','-DNDEBUG','-pthread','-I',
                    build/'engine/src',path,build/'libengine.a','-o',exe],check=True,
                   env={**os.environ,'TMPDIR':str(work)})
    return exe


def builder(path):
    spec=importlib.util.spec_from_file_location('transitions',path)
    mix=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mix)
    if (mix.SECONDS,mix.CUE,mix.RATE)!=(20,8,RATE) or tuple(mix.WEIGHTS)!=(100,75,50,25,0):
        raise ValueError('Unexpected transition design')
    return mix


def cases(mix):
    for i,(a,b) in enumerate(mix.PAIRS):
        for j in range(REPEATS):
            seed=975731 + 7919*(6304 + 137*j + i)
            for left in mix.WEIGHTS:
                styles=a if left==100 else b if not left else f'{a}:{left},{b}:{100-left}'
                yield a,b,seed,100-left,styles


def identify(build,bank,path,single):
    files=sorted(p for p in bank.rglob('*') if p.is_file() and not p.name.startswith('.'))
    assets=[(str(p.relative_to(bank)),sha(p)) for p in files]
    if not assets:
        raise ValueError('Missing instrument bank')
    return {'mgen':sha(build/'mgen'),'bank':hashlib.sha256(json.dumps(assets).encode()).hexdigest(),
            'loader':single,'builder':sha(path),
            'library':sha(build/'libengine.a') if single else None,
            'source':sha(build/'engine/tools/mgen.cpp') if single else None}


def capture(args,mix):
    build=args.build.resolve()
    bank=build/'app/src/main/assets/bank'
    cache=args.cache.resolve()
    cache.mkdir(parents=True,exist_ok=True)
    identity=identify(build,bank,args.builder,args.single_loader)
    manifest=cache/'cache.json'
    if manifest.exists():
        record=json.loads(manifest.read_text())
        if identity!=record['identity']:
            raise ValueError('Different inputs from those already captured')
    else:
        record={'identity':identity,'clips':{}}
    with tempfile.TemporaryDirectory(dir=cache) as tmp:
        work=Path(tmp)
        if all((cache/f'{a}-{b}-{seed}-{right}.wav').exists() and
               sha(cache/f'{a}-{b}-{seed}-{right}.wav')==record['clips'].get(f'{a}-{b}-{seed}-{right}.wav')
               for a,b,seed,right,_ in cases(mix)):
            return
        program=one_loader(build,work) if args.single_loader else build/'mgen'

        if args.single_loader:
            # One request with the original 300-second ceiling. Only the
            # retry schedule differs. Use build.py for the actual cut.
            revised=work/'transition.py'
            revised.write_text(args.builder.read_text().replace('for seconds in (92, 192, 300):',
                                                                'for seconds in (300,):'))
            mix=builder(revised)
        for a,b,seed,right,styles in cases(mix):
            key=f'{a}-{b}-{seed}-{right}.wav'
            dest=cache/key
            if key in record['clips'] and dest.exists() and sha(dest)==record['clips'][key]:
                continue
            pcm,_,_=mix.render(program,bank,styles,seed,work)
            sf.write(dest,pcm,RATE,subtype='PCM_16')
            record['clips'][key]=sha(dest)
            pending=cache/'cache.tmp'
            pending.write_text(json.dumps(record,indent=2))
            pending.replace(manifest)
            print(len(record['clips']),key,flush=True)
    if identity!=identify(build,bank,args.builder,args.single_loader):
        raise ValueError('Generator, analysis design or bank changed during capture')

# Quantities derived solely from PCM. A constant gain cancels before either block.
BANDS=(40,110,320,1000,4000,12000)
LAGS=(8,15,23,35,52,80,125)
RHYTHM=[f'ac{lo*10}_{hi*10}ms' for lo,hi in zip(LAGS,LAGS[1:])]+['peaksPerSec','intervalCV']
SPECTRUM=[f'shareDb{lo}_{hi}' for lo,hi in zip(BANDS,BANDS[1:])]+['centroidHz','rolloff85Hz','flatness']
FIELDS=RHYTHM+SPECTRUM
BLOCKS={'joint':(RHYTHM,SPECTRUM),'rhythm':(RHYTHM,),'spectrum':(SPECTRUM,)}
POSITIONS=(0,25,50,75,100)


def rhythm(amplitude):
    # Positive spectral flux, normalized by joint energy of both adjacent frames.
    delta=np.maximum(0.,np.diff(amplitude,axis=0))
    total=(amplitude**2).sum(axis=1)
    flux=np.sqrt(np.sum(delta**2,axis=1)/np.maximum(total[1:]+total[:-1],1e-14))
    smooth=np.convolve(flux,[.25,.5,.25],mode='same')
    centered=smooth-smooth.mean()
    corr=np.correlate(centered,centered,mode='full')[len(centered)-1:]
    corr=corr/max(corr[0],1e-14)
    peaks=[float(max(corr[l:h])) for l,h in zip(LAGS,LAGS[1:])]
    # One accent per 60ms, retaining the strongest of nearby attacks.
    local=(smooth[1:-1]>smooth[:-2]) & (smooth[1:-1]>=smooth[2:]) & (
            centered[1:-1]>.75*centered.std())
    found=np.flatnonzero(local)+1
    blocked=np.zeros(len(smooth),dtype=bool)
    onsets=[]
    for i in found[np.argsort(-smooth[found],kind='stable')]:
        if not blocked[i]:
            onsets.append(i)
            blocked[max(0,i-5):i+6]=True
    gaps=np.diff(sorted(onsets))
    return peaks+[len(onsets)/20,float(gaps.std()/gaps.mean()) if len(gaps) else 0.]


def features(pcm):
    if pcm.shape!=(20*RATE,2) or not np.isfinite(pcm).all() or not np.max(np.abs(pcm)):
        raise ValueError('Expected non-silent 20 s stereo at 48 kHz')
    data=pcm/np.max(np.abs(pcm))
    n=2048
    bins=np.fft.rfftfreq(n,1/RATE)
    keep=(bins>=BANDS[0]) & (bins<BANDS[-1])
    freq=bins[keep]
    window=np.hanning(n)
    frames=np.lib.stride_tricks.sliding_window_view(data,n,axis=0)[::480]
    power=np.empty((len(frames),len(freq)))
    for start in range(0,len(frames),128):
        x=frames[start:start+128]
        y=np.fft.rfft(x*window,axis=-1)[:,:,keep]
        power[start:start+len(x)]=np.mean(abs(y)**2,axis=1)
    distribution=power.mean(axis=0)
    if not distribution.sum()>0:
        raise ValueError('No energy in analysis bands')
    distribution/=distribution.sum()
    bands=[10*np.log10(max(distribution[(freq>=l)&(freq<h)].sum(),1e-12))
           for l,h in zip(BANDS,BANDS[1:])]
    flatness=np.exp(np.log(np.maximum(distribution,1e-12)).mean())*len(freq)
    spectral=bands+[np.dot(freq,distribution),freq[np.searchsorted(np.cumsum(distribution),.85)],flatness]
    return np.array(rhythm(np.sqrt(power))+spectral)


def project(sets, held, blocks):
    """Fit on two pure endpoints of other sets in this pair. No cross-pair transfer."""
    train=np.delete(sets,held,axis=0)[:,[0,-1],:]
    deviation=train.reshape(-1,sets.shape[-1]).std(axis=0)
    scale=np.zeros_like(deviation)
    for block in blocks:
        cols=[FIELDS.index(k) for k in block if deviation[FIELDS.index(k)]>1e-10]
        if not cols:
            raise ValueError('Constant training block')
        scale[cols]=1/(np.sqrt(len(blocks)*len(cols))*deviation[cols])
    left,right=train.mean(axis=0)*scale
    axis=right-left
    length=np.linalg.norm(axis)
    if length<=1e-10:
        raise ValueError('Pure centroids coincide')
    offset=sets[held]*scale-left
    positions=offset@axis/length**2
    residual=np.linalg.norm(offset-positions[:,None]*axis,axis=1)/length
    steps=np.linalg.norm(np.diff(offset,axis=0),axis=1)/length
    return positions,residual,steps


def tag(a,b):
    return {'first':a,'second':b}


def rounded(row):
    return {k:round(float(v),8) if isinstance(v,(float,np.floating)) else v for k,v in row.items()}


def evaluate(pair,seeds,sets):
    observations,summary=[],[]
    if sets.shape!=(len(seeds),5,len(FIELDS)) or not np.isfinite(sets).all() or len(set(seeds))!=len(seeds):
        raise ValueError('Missing or repeated set')
    for block,parts in BLOCKS.items():
        points=[]
        travel=[]
        for i,seed in enumerate(seeds):
            positions,off,steps=project(sets,i,parts)
            points.append(positions)
            travel.append(steps)
            row={**pair,'block':block,'seed':seed}
            for j,right in enumerate(POSITIONS):
                row['p'+str(right)]=positions[j]
                row['off'+str(right)]=off[j]
                if j: row['stepTo'+str(right)]=steps[j-1]
            observations.append(rounded(row))
        p=np.array(points)
        def nearer(x):
            ties=np.isclose(x,.5,atol=1e-10,rtol=0)
            return float(np.where(ties,.5,x>.5).sum())
        left_hits=nearer(1-p[:,0])
        right_hits=nearer(p[:,4])
        mid=p[:,1:4]
        result=dict(**pair,block=block,sets=len(seeds),leftCorrect=left_hits,rightCorrect=right_hits,
                    pureAccuracy=(left_hits+right_hits)/(2*len(seeds)),pureOrdered=int((p[:,4]>p[:,0]).sum()),
                    middleForward=int((mid[:,2]>mid[:,0]).sum()),bothForward=int((np.diff(mid,axis=1)>0).all(axis=1).sum()),
                    allLeft=int((mid<.5).all(axis=1).sum()),allRight=int((mid>.5).all(axis=1).sum()),
                    firstHalfForward=int((mid[:,1]>mid[:,0]).sum()),
                    secondHalfForward=int((mid[:,2]>mid[:,1]).sum()),
                    medianMiddleShift=np.median(mid[:,2]-mid[:,0]),medianPureShift=np.median(p[:,4]-p[:,0]))
        for j,right in enumerate(POSITIONS):
            result['median'+str(right)]=np.median(p[:,j])
            result['closerRight'+str(right)]=nearer(p[:,j])
            if j: result['medianStepTo'+str(right)]=np.median(np.asarray(travel)[:,j-1])
        summary.append(rounded(result))
    return observations,summary


def save(path,rows):
    with path.open('w',encoding='utf-8',newline='') as f:
        writer=csv.DictWriter(f,fieldnames=rows[0],delimiter='\t',lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)


def extract(cache,mix):
    manifest=json.loads((cache/'cache.json').read_text())
    values=[]
    for a,b,seed,right,_ in cases(mix):
        key=f'{a}-{b}-{seed}-{right}.wav'
        if sha(cache/key)!=manifest['clips'][key]:
            raise ValueError('Modified cut')
        pcm,rate=sf.read(cache/key)
        if rate!=RATE:
            raise ValueError('Expected 48 kHz')
        values.append(dict(**tag(a,b),seed=seed,secondPct=right,wav=manifest['clips'][key],
                           **dict(zip(FIELDS,map(float,features(pcm))))))
    if len(set(r['wav'] for r in values))!=len(values):
        raise ValueError('Repeated excerpt')
    return values,manifest['identity']


def summarize(values,out,mix):
    if len(set(r['wav'] for r in values))!=len(values):
        raise ValueError('Repeated excerpt')
    expected=[(a,b,s,r) for a,b,s,r,_ in cases(mix)]
    if [(r['first'],r['second'],int(r['seed']),int(r['secondPct'])) for r in values]!=expected:
        raise ValueError('Unexpected label, seed, order or missing observation')
    rows,summary=[],[]
    for a,b in mix.PAIRS:
        subset=[r for r in values if (r['first'],r['second'])==(a,b)]
        seeds=[int(r['seed'])for r in subset[::5]]
        sets=np.asarray([[float(r[k])for k in FIELDS]for r in subset]).reshape(REPEATS,5,len(FIELDS))
        sample,totals=evaluate(tag(a,b),seeds,sets)
        rows.extend(sample)
        summary.extend(totals)
    save(out/'folds.tsv',rows)
    save(out/'summary.tsv',summary)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--builder',type=Path,default=Path(__file__).with_name('build.py'))
    parser.add_argument('--build',type=Path)
    parser.add_argument('--cache',type=Path)
    parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--single-loader',action='store_true',help='Use local library with one bank reader')
    parser.add_argument('--summarize',action='store_true',help='Reuse existing descriptor table, without PCM or build')
    args=parser.parse_args()
    mix=builder(args.builder)
    if args.summarize:
        manifest=json.loads((args.out/'inputs.json').read_text())
        if manifest['features']!=sha(args.out/'features.tsv') or manifest['builder']!=sha(args.builder):
            raise ValueError('Descriptor table or design changed')
        with (args.out/'features.tsv').open() as f:
            values=list(csv.DictReader(f,delimiter='\t'))
    else:
        if not (args.build and args.cache):
            parser.error('Supply --build and a private --cache for the generated cuts')
        capture(args,mix)
        values,identity=extract(args.cache,mix)
        args.out.mkdir(exist_ok=True,parents=True)
        save(args.out/'features.tsv',values)
        identity.update(features=sha(args.out/'features.tsv'),numpy=np.__version__,soundfile=sf.__version__)
        (args.out/'inputs.json').write_text(json.dumps(identity,indent=2)+'\n')
    summarize(values,args.out,mix)


if __name__=='__main__':
    main()

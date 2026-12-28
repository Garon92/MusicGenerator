"""Measure additive mono buses in the actual song, including the sidechain.

Build a temporary observer from engine.cpp. No tap or file I/O in Android.
Checks the sum sample-by-sample before EQ and the nonlinear master. Two
extra taps with pre-compression kick and snare are diagnostics only.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
from pathlib import Path
import subprocess
import tempfile
import numpy as np

STEMS = ('drums', 'bass', 'backing', 'front', 'fx', 'sum', 'drykick', 'drysnare')
BANDS = ('sub', 'low_mid', 'presence', 'air')
RATE, SIZE = 48000, 4096
EDGES = np.searchsorted(np.fft.rfftfreq(SIZE, 1/RATE), [0, 150, 800, 4000, 24001])
WINDOW = np.hanning(SIZE).reshape(1,-1,1)


def instrument(src, lib, work):
    data = (src/'src/engine.cpp').read_text()
    def insert(needle, code):
        nonlocal data
        if data.count(needle) != 1:
            raise ValueError('Observer incompatible with mixer: '+needle)
        data = data.replace(needle, code+'\n'+needle)
    insert('    float before = 0, after = 0, leadPeak = 0;', '    float taps[kBlock][8]{};')
    insert('            bus[0][k] += a;', '''            if (part == CKick || part == CSnare)
                taps[k][part == CKick ? 6 : 7] += .5f*(a+b);''')
    insert('        lo = std::max(lo, std::fabs(bs)', '''        taps[k][0] = .5f*(drum[0][k]+drum[1][k]);
        taps[k][1] = bs;
        taps[k][2] = .5f*(body[0][k]+body[1][k])*d;
        taps[k][3] = .5f*(solo[0][k]+solo[1][k])*ds;
        taps[k][4] = .5f*(wet[0][k]+wetD[0][k]+wet[1][k]+wetD[1][k])*dw;
        taps[k][5] = .5f*(buf[0][k]+buf[1][k]);''')
    insert('    tiltLow.run(buf[0], buf[1], kBlock);', '''
    static FILE* const observation = std::fopen("taps.f32","wb");
    if (!observation || std::fwrite(taps,sizeof taps,1,observation)!=1) std::abort();''')
    (work/'tap.cpp').write_text('#include <cstdio>\n'+data)
    program = work/'collect'
    subprocess.run(['c++','-std=c++20','-O3','-DNDEBUG','-fno-math-errno','-ffp-contract=fast',
                    '-fno-trapping-math','-I'+str(src/'src'),str(work/'tap.cpp'),
                    str(src/'tools/mgen.cpp'),str(lib),'-o',str(program)],check=True)
    return program


def measure(case):
    program, bank, key, pieces = case
    style, seed = key
    samples = RATE*int(pieces[-1][1])
    with tempfile.TemporaryDirectory() as d:
        subprocess.run([program, '--bank', bank, '--styles', style, '--seed',seed,
                        '--sec',str(samples//RATE)], cwd=d, check=True, stderr=subprocess.PIPE)
        streams = np.memmap(Path(d)/'taps.f32', dtype='=f4', mode='r').reshape(-1,len(STEMS))
        if not 0 <= len(streams)-samples < 512:
            raise ValueError('Unequal durations')
        groups = {}
        for start,end,section in pieces:
            x = streams[round(start*RATE):min(samples,round(end*RATE))]
            n = len(x)//SIZE
            if n==0:
                raise ValueError('Empty passage')
            sums = np.zeros((len(BANDS),len(STEMS)))
            for first in range(0,n,64):
                part = x[first*SIZE:min(first+64,n)*SIZE].reshape(-1,SIZE,len(STEMS))
                error = np.max(np.abs(part[:,:,:5].sum(axis=-1)-part[:,:,5]))
                if not error < 1.e-5:
                    raise ValueError('Invalid bus addition')
                power = np.square(np.abs(np.fft.rfft(part*WINDOW,axis=1))).sum(axis=0)
                for i,(l,h) in enumerate(zip(EDGES, EDGES[1:])):
                    sums[i] += power[l:h].sum(axis=0)
            for label in ('all',section):
                g = groups.setdefault(label,[0,np.zeros_like(sums)])
                g[0] += n
                g[1] += sums
        result=[]
        for section,(frames,sums) in groups.items():
            # A common reference across buses. The share of each bus is
            # calculated from separate powers, not the sum with interference.
            db = 10*np.log10(1.e-14 + 2*sums/(frames*SIZE*np.sum(WINDOW**2)))
            for band,levels in zip(BANDS,db):
                result.append(dict(style=style,seed=seed,section=section,band=band,
                                   **{s:round(v,5) for s,v in zip(STEMS,levels)}))
        return result


def collect(args):
    with tempfile.TemporaryDirectory() as tmp:
        program = instrument(args.engine.resolve(),args.lib.resolve(),Path(tmp))
        songs={}
        with args.probe.open() as f:
            for r in csv.DictReader(f,delimiter='\t'):
                if r['style'] in args.styles and int(r['seed']) in {
                        975731+7919*i for i in range(args.start,args.start+args.count)}:
                    a = float(r['start'])
                    songs.setdefault((r['style'],r['seed']),[]).append((a,a+float(r['seconds']),r['section']))
        if len(songs) != len(set(args.styles))*args.count:
            raise ValueError('Missing songs')
        cases=[(program,args.bank.resolve(),key,songs[key]) for key in sorted(songs)]
        with ThreadPoolExecutor(args.jobs) as pool, args.out.open('w') as f:
            w = csv.DictWriter(f, fieldnames=['style','seed','section','band',*STEMS],
                               delimiter='\t', lineterminator='\n')
            w.writeheader()
            for group in pool.map(measure,cases):
                w.writerows(group)
                f.flush()
                print(group[0]['style'],group[0]['seed'],flush=True)


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for key in ('engine','lib','probe','bank','out'):
        p.add_argument('--'+key,type=Path,required=True)
    p.add_argument('--count',type=int,default=2)
    p.add_argument('--start',type=int,default=410)
    p.add_argument('--styles',nargs='+',default='dnb garage chiptune videogamemusic punk ragtime flamenco'.split())
    p.add_argument('--jobs',type=int,default=2)
    collect(p.parse_args())

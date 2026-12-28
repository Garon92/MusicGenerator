"""Fit conservative studio corrections offline, never using held-out artists.

Run from repository root with the archived 1.21 renders. This is a grid search
over approximations of changes in *relative* energy, not an audio evaluator.
Validate the result by rendering a different set of seeds.
"""
import argparse
from collections import defaultdict
from itertools import product
import json
from pathlib import Path
import numpy as np
from references_fetch import LABELS, table

BANDS = ('low', 'middle_low', 'middle_high', 'high')
# Log-spaced quadrature inside the four MusicExtractor bands. There is
# no per-frequency spectrum in the training data.
FREQ = np.stack([np.geomspace(a,b,24) for a,b in
                 [(35,150), (150,800), (800,4000), (4000,16000)]])


def response(gains):
    """Power response of the low shelf, bell and high shelf in dsp.h."""
    z = np.exp(-2j*np.pi*FREQ/48000)
    power = 1.
    for i, hz in enumerate((165,1580,4200)):
        a = 10.**(gains[:,i,None,None]/40)
        w = 2*np.pi*hz / 48000
        c, s = np.cos(w), np.sin(w)
        if i == 1:
            alpha = s/(2*.62)
            numerator = (1+alpha*a)-2*c*z+(1-alpha*a)*z*z
            denominator = (1+alpha/a)-2*c*z+(1-alpha/a)*z*z
        else:
            sign = -1 if i == 0 else 1
            q = np.sqrt(2*a)*s
            x, y = a+1, a-1
            num, den = x+sign*y*c, x-sign*y*c
            numerator = a*((num+q)-2*sign*(y+sign*x*c)*z+(num-q)*z*z)
            denominator = (den+q)+2*sign*(y-sign*x*c)*z+(den-q)*z*z
        power = power * np.abs(numerator/denominator)**2
    return power.mean(axis=-1)


def db(rows):
    x = np.asarray([[float(r[k]) for k in BANDS] for r in rows])
    if not np.all(np.isfinite(x)):
        raise ValueError('bad spectrum')
    return x


def fit(real, synth, grid, transfer):
    lo, mid, hi = np.quantile(real, [.25,.5,.75], axis=0)
    # A heterogeneous set of recordings is a weak reason to change a mix.
    uncertainty = np.maximum(1.75, (hi-lo)/1.349)
    # Extrapolate one master EQ change per band, then normalise the total
    # energy again. Regularisation favours small moves over matching a mean.
    adjusted = 10.**(synth[None,:,:]/10)*transfer[:,None,:]
    projected = 10*np.log10(adjusted/adjusted.sum(axis=2,keepdims=True))
    error = (projected-mid)/uncertainty
    distance = np.mean(np.sqrt(1 + error**2)-1,axis=2)
    objective = distance.mean(axis=1) + .011*np.sum(grid**2,axis=1)
    # Never sacrifice one of the two training songs for a better mean.
    identity = np.flatnonzero((grid==0).all(axis=1)).item()
    objective[np.any(distance>distance[identity]+1e-8,axis=1)] = np.inf
    return grid[np.argmin(objective)]


def tune(ref, folder):
    refs, audio = defaultdict(list), defaultdict(list)
    for row in table(ref/'acoustic.tsv'):
        if row['split']=='train':
            refs[row['style']].append(row)
    for path in sorted(folder.glob('*.json')):
        record = json.loads(path.read_text())
        if int(record['seed']) in (975731,983650):
            audio[record['style']].append(record['features'])
    grid = np.array(list(product(np.arange(-1.5,1.51,.5), np.arange(-1.5,2.01,.5), np.arange(-1.5,2.01,.5))))
    transfer = response(grid)
    for entry in table(LABELS):
        k=entry['style']
        if len(audio[k]) != 2:
            raise ValueError('Expected paired 1.21 development renders of '+k)
        if entry['proxy'] in ('both','recording') or len(refs[k]) < 6:
            continue
        yield k, fit(db(refs[k]),db(audio[k]),grid,transfer)


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('references', type=Path)
    p.add_argument('audio', type=Path)
    p.add_argument('output', type=Path)
    a=p.parse_args()
    settings=list(tune(a.references,a.audio))
    if not settings:
        raise ValueError('Missing training data')
    with a.output.open('w') as f:
        print('// Offline studio.py, training split only. Low shelf, presence and high shelf in dB.',file=f)
        for style, gains in settings:
            print('{"%s", %s},'%(style, ', '.join(f'{v:.1f}f' for v in gains)),file=f)

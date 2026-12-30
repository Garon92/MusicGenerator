# timbre.py TAKES… — how alike the voices of the recorded blocks are: median pitch and distance of the average spectrum envelope (MFCC) between every two takes
import sys, os, json, numpy as np, soundfile as sf, librosa, warnings
warnings.filterwarnings('ignore')
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox')
def feature(name):
    x, sr = sf.read(f'{here}/stems/{name}.vox.flac', always_2d=True); x = x.mean(1)
    if sr != 16000: x = librosa.resample(x, orig_sr=sr, target_sr=16000); sr = 16000
    out = []
    n = 16000 * 6
    for k in range(0, len(x) - n + 1, n):
        y = x[k:k + n]
        if np.sqrt((y ** 2).mean()) < .01: continue
        m = librosa.feature.mfcc(y=y, sr=sr, n_mfcc=20, hop_length=256); e = librosa.feature.rms(y=y, hop_length=256)[0]
        loud = e > .3 * np.percentile(e, 90); f0 = librosa.yin(y, fmin=65, fmax=420, sr=sr, hop_length=256)
        L = min(m.shape[1], len(loud), len(f0)); mm = m[1:, :L][:, loud[:L]]
        out.append((np.median(f0[:L][loud[:L]]), mm.mean(1)))
    return out
F = {n: feature(n) for n in sys.argv[1:]}
def dist(a, b, same): return np.median([np.linalg.norm(p[1] - q[1]) for i, p in enumerate(a) for j, q in enumerate(b) if not same or i != j])
print('take'.ljust(12), 'pitch', *[n.rjust(10) for n in F])
for n in F: print(n.ljust(12), f'{np.median([p[0] for p in F[n]]):5.0f}', *[f'{dist(F[n], F[k], n == k):10.0f}' for k in F])

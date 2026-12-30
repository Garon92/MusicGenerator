"""chords.py NAMES — which chords the band plays under every sung block, by half bars. Writes stems/<name>.chords.json"""
import sys, os, json, glob, numpy as np, soundfile as sf, scipy.signal as ss, soxr
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox'); N = 'C C# D Eb E F F# G Ab A Bb B'.split()
KINDS = {'M': [0, 4, 7], 'm': [0, 3, 7], '7': [0, 4, 7, 10], 'j': [0, 4, 7, 11], 'n': [0, 3, 7, 10], 's': [0, 5, 7], 'd': [0, 3, 6]}
MAJ = np.array([6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88]); MIN = np.array([6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17])
def spectrum(x, sr):
    n = 8192; hop = 1024; f, t, S = ss.stft(x, sr, nperseg=n, noverlap=n - hop, padded=False, boundary=None); return f, t, np.abs(S)
def tuning(f, S):
    """how many cents the song is above 440"""
    band = (f > 180) & (f < 2200); P = S.mean(1); best = []; idx = np.where(band)[0]
    pk = [i for i in idx if P[i] > P[i - 1] and P[i] > P[i + 1] and P[i] > 2.5 * np.median(P[max(0, i - 30):i + 30])]; z = 0
    for i in pk: a, b, c = np.log(P[i - 1:i + 2] + 1e-12); d = .5 * (a - c) / (a - 2 * b + c); fr = (i + d) * (f[1] - f[0]); z += P[i] * np.exp(2j * np.pi * 12 * np.log2(fr / 440))
    return float(np.angle(z) / 2 / np.pi * 100)
def chroma(f, S, lo, hi, cents):
    m = (f > lo) & (f < hi); p = 12 * np.log2(f[m] / 440) + 69 - cents / 100; k = np.round(p).astype(int); w = np.exp(-((p - k) / .22) ** 2) * (1 / (1 + (f[m] / 900) ** 1.2)); C = np.zeros((12, S.shape[1])); np.add.at(C, k % 12, (S[m] ** 1) * w[:, None]); return C
def analyse(name):
    S0 = f'{here}/stems/{name}'; x, sr = sf.read(S0 + '.band.flac', dtype='float32', always_2d=True); x = soxr.resample(x.mean(1), sr, 22050); sr = 22050; f, t, S = spectrum(x, sr); c = tuning(f, S)
    hi = chroma(f, S, 160, 2200, c); lo = chroma(f, S, 40, 170, c); hi /= hi.sum(0) + 1e-6; lo /= lo.sum(0) + 1e-6; K = hi.mean(1) + .5 * lo.mean(1)
    key = max(((np.corrcoef(np.roll(p, r), K)[0, 1], r, mi) for r in range(12) for mi, p in ((False, MAJ), (True, MIN)))); r, mi = key[1], key[2]
    scale = {(r + d) % 12 for d in ([0, 2, 3, 5, 7, 8, 10] if mi else [0, 2, 4, 5, 7, 9, 11])}
    def likes(a, b):
        """the score of every chord between two moments"""
        m = (t >= a) & (t < b); h, l = hi[:, m].mean(1), lo[:, m].mean(1); out = {}
        for root in range(12):
            for kd, iv in KINDS.items():
                T = np.zeros(12); T[[(root + i) % 12 for i in iv]] = [1, .85, .9] + [.55] * (len(iv) - 3); T /= np.linalg.norm(T); s = float(h @ T / (np.linalg.norm(h) + 1e-9)) + .42 * float(l[root]) + .10 * float(l[(root + 7) % 12])
                s -= .035 * (kd in '7jn') + .13 * (kd in 'sd') + .07 * sum((root + i) % 12 not in scale for i in iv); out[(root, kd)] = s
        return out
    B = json.load(open(S0 + '.blocks.json')); R = []
    for b in B:
        P = b['beat']; H = [likes(b['down'] + (2 * k + .1) * P, b['down'] + (2 * k + 2) * P) for k in range(2 * b['bars'])]
        # a chord lasts a whole bar unless the second half is clearly another one
        seq = []
        for k in range(0, len(H), 2):
            both = {q: H[k][q] + H[k + 1][q] for q in H[k]}; one = max(both, key=both.get); p, q = max(H[k], key=H[k].get), max(H[k + 1], key=H[k + 1].get)
            seq += [p, q] if p[0] != q[0] and H[k][p] + H[k + 1][q] > both[one] + .16 else [one, one]
        R.append(dict(text=b['text'], hook=b['hook'], bars=b['bars'], chords=''.join('0123456789ab'[(a - r) % 12] + kd for a, kd in seq), names=' '.join(N[a] + ('' if kd == 'M' else kd) for a, kd in seq[::2]), half=[N[a] + kd for a, kd in seq]))
    out = dict(name=name, key=r, minor=mi, sure=round(key[0], 2), cents=round(c, 1), blocks=R); json.dump(out, open(S0 + '.chords.json', 'w'), indent=1, ensure_ascii=False); return out
if __name__ == '__main__':
    for f in sorted(glob.glob(here + '/stems/*.blocks.json')):
        n = os.path.basename(f)[:-12]
        if not any(n.startswith(a) for a in sys.argv[1:]): continue
        o = analyse(n); print(f"{n}: {N[o['key']]} {'minor' if o['minor'] else 'major'} ({o['sure']}), {o['cents']:+.0f} cents")
        for b in o['blocks']: print(f"   {'hook ' if b['hook'] else 'verse'} {b['bars']} bars  {b['names']:60s} {b['text'][:40]}")

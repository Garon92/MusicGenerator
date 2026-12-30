"""place.py NAMES — four lines at a time: finds the beat of the drums under them, their first downbeat and how surely. Writes stems/<name>.blocks.json.
The tempo of a made song floats a little, so every block gets a pulse of its own."""
import sys, os, json, glob, numpy as np, soundfile as sf, scipy.signal as ss
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox'); HOP = 64
def onsets(x, sr, lo, hi):
    y = ss.sosfilt(ss.butter(4, [lo, hi], 'band', fs=sr, output='sos'), x); n = len(y) // HOP; e = np.sqrt((y[:n * HOP].reshape(n, HOP) ** 2).mean(1)); e = np.convolve(e, np.ones(4) / 4, 'same')
    o = np.maximum(0, np.log(e + 1e-3) - np.log(np.concatenate([np.full(6, e[0]), e[:-6]]) + 1e-3)) * np.sqrt(e + 1e-6); return np.convolve(o, np.hanning(11) / 5, 'same')
def local(o, sr, beats, a, b, P0):
    """the steady pulse that suits the tracked beats and the strokes between a and b"""
    t = beats[(beats > a - 2) & (beats < b + 2)]; best = (-1, P0, a)
    if len(t) < 6: return 0, P0, a
    for P in P0 * np.linspace(.965, 1.035, 141):
        z = np.exp(2j * np.pi * t / P).mean()
        if abs(z) > best[0]: best = (abs(z), P, np.angle(z) / 2 / np.pi * P % P)
    con, P1, s1 = best; ks = lambda P, s: np.arange(np.ceil((a - s) / P), np.floor((b - s) / P) + 1); top = (-1, P1, s1); mid = (a + b) / 2; k0 = round((mid - s1) / P1); m1 = s1 + k0 * P1
    for P in P1 * np.linspace(.992, 1.008, 65):
        for d in np.linspace(-.05, .05, 51):
            s = m1 + d - k0 * P; g = ks(P, s); at = lambda f: np.clip(((s + (g + f) * P) * sr / HOP).astype(int), 0, len(o) - 1); v = o[at(0)].mean() + .45 * o[at(.5)].mean() - .3 * o[at(.25)].mean()
            if v > top[0]: top = (v, P, s)
    return con, top[1], top[2]
def place(name):
    S = f'{here}/stems/{name}'; r = json.load(open(S + '.fit.json')); d, sr = sf.read(S + '.drums.flac', dtype='float32', always_2d=True); d = d.mean(1); B = json.load(open(S + '.beats.json')); beats, down = np.array(B['beats']), np.array(B['down'])
    allo, kick, snare = onsets(d, sr, 30, 12000), onsets(d, sr, 35, 120), onsets(d, sr, 900, 6000); P0 = r['beat']; L = r['lines']; out = []; i = 0
    while i + 4 <= len(L):
        g = L[i:i + 4]
        if len({l['sect'] for l in g}) > 1: i += 1; continue
        i += 4
        if sum('a' in l for l in g) < 3 or 'a' not in g[0]: continue
        known = [(k, l['a']) for k, l in enumerate(g) if 'a' in l]; a, b = g[0]['a'], max(l['b'] for l in g if 'b' in l)
        con, P, s = local(allo, sr, beats, a - .5, b + .3, P0); per = np.median([(y[1] - x[1]) / (y[0] - x[0]) for x, y in zip(known, known[1:])]) / P; step = 8 if per > 5.6 else 4 if per > 2.6 else 2
        # The first beat: the drums know whether it is odd or even, the tracker and the lines which of the two.
        score = []
        for one in range(4):
            tt = np.array([s + (np.ceil((a - 2 - s) / P) // 4 * 4 + one + 4 * k) * P for k in range(-2, 14)]); tt = tt[(tt > a - 4 * P) & (tt < b + P)]; at = lambda f, o: o[np.clip(((tt + f * P) * sr / HOP).astype(int), 0, len(o) - 1)].mean()
            k = (at(0, kick) - at(1, kick) - at(3, kick) + .5 * at(2, kick)) / (kick.mean() * 4 + 1e-9); n = (at(1, snare) + at(3, snare) - at(0, snare) - at(2, snare)) / (snare.mean() * 4 + 1e-9)
            if 60 / P > 122: n = (3 * at(2, snare) - at(0, snare) - at(1, snare) - at(3, snare)) / (snare.mean() * 5 + 1e-9)      # half time: the snare falls on the third beat only
            tr = np.mean([np.min(np.abs(tt - x)) < .15 * P for x in down[(down > a - 1) & (down < b + 1)]] or [0]); off = np.array([(x - s) / P - one - step * kk for kk, x in known]); ph = (off + 2) % 4 - 2; words = np.mean(np.exp(-((ph + .1) / .9) ** 2))
            score.append((np.tanh(k) * .5 + np.tanh(n) * .8 + 1.1 * tr + 1.6 * words, one, float(words), float(tr)))
        score.sort(reverse=True); one = score[0][1]; off = np.array([(x - s) / P - one - step * kk for kk, x in known]); n0 = round(float(np.median(off)) / 4) * 4 + one; D = s + n0 * P; ends = (b - D) / P
        gaps = np.array([(x - D) / P - step * kk for kk, x in known]); acc = [l['acc'] for l in g]
        out.append(dict(name=name, text=g[0]['text'], hook=g[0]['sect'].startswith('Ch'), step=step, bars=step, down=round(D, 4), beat=round(P, 5), bpm=round(60 / P, 2), steady=round(float(con), 2), sure=round(score[0][0] - score[1][0], 2), a=a, b=b, inn=round((a - D) / P, 2), out=round(ends, 2), spread=round(float(np.abs(gaps - np.median(gaps)).max()), 2), acc=round(float(np.mean(acc)), 2), low=round(min(acc), 2), split=[round((g[1]['b'] - D) / P, 2), round((g[2]['a'] - D) / P, 2)] if 'b' in g[1] and 'a' in g[2] else None, lines=[l['text'] for l in g]))
    json.dump(out, open(S + '.blocks.json', 'w'), indent=1, ensure_ascii=False); return out
if __name__ == '__main__':
    for f in sorted(glob.glob(here + '/stems/*.fit.json')):
        name = os.path.basename(f)[:-9]
        if sys.argv[1:] and not any(name.startswith(a) for a in sys.argv[1:]): continue
        for b in place(name): print(f"{name:9s} {'hook ' if b['hook'] else 'verse'} acc {b['acc']:.2f} low {b['low']:.2f}  {b['bpm']:6.2f} bpm steady {b['steady']:.2f} sure {b['sure']:5.2f}  first word {b['inn']:5.2f} end {b['out']:5.2f} of {4 * b['step']:2d} spread {b['spread']:.2f}  {b['text'][:44]}")

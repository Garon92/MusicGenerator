"""fit.py NAMES — puts what was performed on the beat: finds every written line in the voice, its bar, and how well it can be understood. Writes stems/<name>.fit.json."""
import sys, os, re, json, glob, unicodedata, numpy as np, soundfile as sf
from difflib import SequenceMatcher
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox')
def norm(w):
    """the bare letters: without accents in Latin script, all of them in any other"""
    d = unicodedata.normalize('NFKD', w.lower()); a = re.sub(r"[^a-z0-9]", '', d.encode('ascii', 'ignore').decode())
    return a if a or all(ord(c) < 0x370 for c in d) else ''.join(c for c in d if unicodedata.category(c)[0] in 'LNM')
def parts(w):
    """Chinese and Japanese are written without spaces, so every sign counts for itself there"""
    return list(w) if any('\u3040' <= c <= '\u9fff' for c in w) else re.split(r"[\s-]+", w)
NUM = {'3': 'three', '10': 'ten', '2': 'two', '4': 'four', '1': 'one', '99': 'ninetynine', '63': 'sixtythree', '100': 'hundred', '12': 'twelve'}
def grid(beats, bpm, drums, sr):
    """a steady pulse through the tracked beats, sharpened on the drums themselves"""
    b = np.array(beats); best = (0, 60 / bpm, 0)
    for P in 60 / bpm * np.linspace(.97, 1.03, 241):
        z = np.exp(2j * np.pi * b / P).mean()
        if abs(z) > best[0]: best = (abs(z), P, np.angle(z) / 2 / np.pi * P % P)
    con, P, t0 = best; hop = 64
    e = np.sqrt(np.convolve(drums ** 2, np.ones(256) / 256, 'same')[::hop]); o = np.maximum(0, np.diff(np.log(e + 1e-3), prepend=np.log(e[0] + 1e-3))); o = np.convolve(o, np.hanning(9) / 4, 'same'); n = int(len(drums) / sr / P)
    top = (-1, P, t0)
    for p in P * np.linspace(.998, 1.002, 41):
        for s in np.linspace(-.05, .05, 41):
            at = ((t0 + s + np.arange(n) * p / 2) * sr / hop).astype(int); at = at[(at >= 0) & (at < len(o))]; v = o[at].mean()
            if v > top[0]: top = (v, p, (t0 + s) % p)
    return con, top[1], top[2]
def fit(name, jobs):
    j = jobs[name.rsplit('-', 1)[0]]; S = f'{here}/stems/{name}'; v, sr = sf.read(S + '.vox.flac', dtype='float32', always_2d=True); v = v.mean(1); d, _ = sf.read(S + '.drums.flac', dtype='float32', always_2d=True); d = d.mean(1)
    B = json.load(open(S + '.beats.json')); W = [dict(w, a=max(w['a'], w['b'] - max(.3, .075 * len(w['w'])))) if w['b'] - w['a'] > .8 else w for w in json.load(open(S + '.words.json'))]; con, P, t0 = grid(B['beats'], j['bpm'], d, sr)
    k = np.round((np.array(B['down']) - t0) / P).astype(int) % 4 if B['down'] else np.array([0]); c = np.bincount(k, minlength=4); one = int(c.argmax()); T0 = t0 + one * P; bar = 4 * P
    if T0 > .5 * bar: T0 -= bar
    lines, sect = [], ''
    for raw in j['lyrics'].split('\n'):
        raw = raw.strip()
        if raw.startswith('['): sect = raw.strip('[]').split(' -')[0]; continue
        if raw: lines.append((sect, raw))
    want = [(norm(w), i) for i, (s, l) in enumerate(lines) for w in parts(l) if norm(w)]
    W = [dict(w, w=c, a=w['a'] + (w['b'] - w['a']) * k / n, b=w['a'] + (w['b'] - w['a']) * (k + 1) / n) for w in W for n, k, c in [(len(parts(w['w'])), k, c) for k, c in enumerate(parts(w['w']))]]
    got = [(NUM.get(norm(w['w']), norm(w['w'])), w) for w in W if norm(w['w'])]
    hit = {}
    # word by word, close spellings count
    A, G = [w for w, _ in want], [w for w, _ in got]; n, m = len(A), len(G); D = np.zeros((n + 1, m + 1)); D[:, 0] = np.arange(n + 1); D[0] = np.arange(m + 1); sim = lambda a, b: 0 if a == b else 1 - SequenceMatcher(None, a, b).ratio()
    C = {}
    for x in range(n):
        for y in range(m):
            c = C.setdefault((A[x], G[y]), sim(A[x], G[y])); D[x + 1, y + 1] = min(D[x, y] + 1.4 * c, D[x, y + 1] + 1, D[x + 1, y] + 1)
    x, y = n, m
    while x and y:
        c = C[(A[x - 1], G[y - 1])]
        if abs(D[x, y] - D[x, y - 1] - 1) < 1e-9: y -= 1        # a line that is sung twice counts the first time
        elif abs(D[x, y] - D[x - 1, y - 1] - 1.4 * c) < 1e-9:
            if c < .45: hit[x - 1] = (got[y - 1][1], 1 - c)
            x, y = x - 1, y - 1
        elif abs(D[x, y] - D[x - 1, y] - 1) < 1e-9: x -= 1
        else: y -= 1
    out = []
    for i, (s, l) in enumerate(lines):
        idx = [q for q, (w, k) in enumerate(want) if k == i]; h = [(q, hit[q]) for q in idx if q in hit]; acc = sum(c for _, (_, c) in h) / max(1, len(idx))
        if not h: out.append(dict(sect=s, text=l, acc=0)); continue
        out.append(dict(sect=s, text=l, acc=round(acc, 2), a=min(w['a'] for _, (w, _) in h), b=max(w['b'] for _, (w, _) in h), whole=idx[0] in hit and idx[-1] in hit))
    for l in out:
        if 'a' in l: l['pos'] = round((l['a'] - T0) / bar, 3); l['to'] = round((l['b'] - T0) / bar, 3)
    r = dict(name=name, steady=round(float(con), 3), bpm=round(60 / P, 3), t0=T0, beat=P, onbeat=float(c.max() / max(1, c.sum())) if hasattr(c, 'max') else 0, lines=out, acc=round(float(np.mean([l['acc'] for l in out])), 3), wer=round(float(D[n, m]) / max(1, n), 3))
    k = np.bincount((np.round((np.array(B['down']) - t0) / P).astype(int) % 4) if B['down'] else [0], minlength=4); r['onbeat'] = round(float(k.max() / k.sum()), 2); json.dump(r, open(S + '.fit.json', 'w'), ensure_ascii=False, indent=1); return r
if __name__ == '__main__':
    jobs = {}
    for f in [f for f in (os.path.dirname(os.path.realpath(__file__)) + '/takes.json', *sorted(glob.glob(here + '/jobs*.json'))) if os.path.exists(f)]: jobs.update({j['id']: j for j in json.load(open(f))})
    for f in sorted(glob.glob(here + '/stems/*.words.json')):
        name = os.path.basename(f)[:-11]
        if sys.argv[1:] and not any(name.startswith(a) for a in sys.argv[1:]): continue
        r = fit(name, jobs); print(f"\n{name}: words right {r['acc']:.2f} (wer {r['wer']:.2f}), pulse {r['steady']:.2f}, {r['bpm']:.2f} bpm, downbeats agree {r['onbeat']:.2f}")
        for l in r['lines']: print(f"  {l['sect'][:9]:9s} {l['acc']:.2f}  " + (f"bar {l['pos']:6.2f} - {l['to']:6.2f}  " if 'pos' in l else 'not heard        ') + l['text'][:60])

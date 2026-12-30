"""tune.py NAMES — sung takes: the bar lines under every block, its chords and the notes that are sung over them.
A chorus is sung the same way every time, so its repeats vote together. Rewrites the first beat and the pulse of every block in stems/<name>.blocks.json
(the first guess stays in blocks0) and writes stems/<name>.chords.json."""
import sys, os, json, glob, shutil, warnings, numpy as np, soundfile as sf, soxr; warnings.filterwarnings('ignore')
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox')
import chords as ch, librosa
from place import onsets, HOP
VOICE = float(os.environ.get('VOICE', '.42'))                  # how much the sung notes decide about the chords; nobody will hear the band they were sung with
SHAPE = {'M': [0, 4, 7], 'm': [0, 3, 7], '7': [0, 4, 7, 10], 'j': [0, 4, 7, 11], 'n': [0, 3, 7, 10], 's': [0, 5, 7], 'd': [0, 3, 6]}
COST = {'M': 0, 'm': 0, '7': .06, 'j': .06, 'n': .05, 's': .17, 'd': .18}
def count(beats):
    """the number of every tracked beat; where the tracker left one out the count goes on, a doubled one is dropped"""
    P = np.median(np.diff(beats)); t, k = [beats[0]], [0]
    for i in range(1, len(beats)):
        near = np.diff(beats[max(0, i - 9):i + 9]); good = near[(near > .7 * P) & (near < 1.4 * P)]; p = np.median(good) if len(good) else P; n = int(round((beats[i] - t[-1]) / p))
        if n < 1: continue
        t.append(beats[i]); k.append(k[-1] + n)
    return np.array(t), np.array(k)
def pulse(o, sr, beats, a, b, P0):
    """one steady pulse between two moments: it goes through most of the tracked beats and through the strokes of the drums. The tracker may lose half a beat for a while, so only a majority counts."""
    t = beats[(beats > a - 2.5) & (beats < b + 2.5)]; k0 = (a + b) / 2; best = (-1, P0, a); o = o / (np.percentile(o, 97) + 1e-9)
    for P in P0 * np.linspace(.975, 1.025, 101):
        q = (t - k0) / P; ph = np.arange(0, 1, .04); near = np.exp(-(((q[:, None] - ph[None] + .5) % 1 - .5) * P / .030) ** 2).mean(0); j = int(np.argmax(near)); g = np.arange(np.ceil((a - k0) / P), (b - k0) / P); i = np.clip(((k0 + (g + ph[j]) * P) * sr / HOP).astype(int), 0, len(o) - 1); h = np.clip(((k0 + (g + ph[j] + .25) * P) * sr / HOP).astype(int), 0, len(o) - 1)
        v = near[j] + .25 * (np.minimum(o[i], 1).mean() - np.minimum(o[h], 1).mean())
        if v > best[0]: best = (v, P, k0 + ph[j] * P)
    top = (-1, best[1], best[2])
    for P in best[1] * np.linspace(.9975, 1.0025, 21):
        for d in np.linspace(-.024, .024, 13):
            s = best[2] + d; r = np.abs(((t - s) / P + .5) % 1 - .5) * P; g = np.arange(np.ceil((a - s) / P), (b - s) / P); i = np.clip(((s + g * P) * sr / HOP).astype(int), 0, len(o) - 1); v = np.exp(-(r / .025) ** 2).mean() + .35 * np.minimum(o[i], 1).mean()
            if v > top[0]: top = (v, P, s)
    r = np.abs(((t - top[2]) / top[1] + .5) % 1 - .5) * top[1]; return top[1], top[2], float((r < .045).mean())
def sway(o, sr, s, P, a, b):
    """how far the strokes run away from the steady pulse: in windows of two bars, in ms, and in how many of them one can tell"""
    out = []; D = np.arange(-.13, .1301, .005); g = np.arange(np.ceil((a - s) / P), (b - s) / P)
    for i in range(0, len(g) - 5, 4):
        w = s + g[i:i + 8] * P; v = np.array([(o[np.clip(((w + d) * sr / HOP).astype(int), 0, len(o) - 1)].mean() + .35 * o[np.clip(((w + P / 2 + d) * sr / HOP).astype(int), 0, len(o) - 1)].mean()) for d in D]); v = np.convolve(v, [.25, .5, .25], 'same'); near = np.abs(D) < min(.13, P / 4 * .8); j = np.argmax(np.where(near, v, -1))
        if v[j] > 1.6 * np.median(v): out.append(D[j] * 1000)
    return out
def path(drums, band, sr, s, P, bars):
    """the way of the recorded band around the steady pulse, in windows of two bars: the smoothest one through the strokes. Where the drums are silent the others know the beat."""
    top = 1.15 * P / 4; D = np.arange(-round(top / .01), round(top / .01) + 1) * .01; V = []; Q = list(range(-4, 4 * bars + 5, 4)); nd, nb = np.percentile(drums, 97) + 1e-9, np.percentile(band, 97) + 1e-9
    def look(o, i, n):
        w = s + np.arange(i, i + 8) * P; at = lambda d: np.minimum(o[np.clip(((w + d) * sr / HOP).astype(int), 0, len(o) - 1)] / n, 1.5).mean()
        return np.array([max(at(d + e) + .35 * at(d + e + P / 2) for e in (-.006, 0, .006)) for d in D])
    for i in Q:
        a, b = look(drums, i, nd), look(band, i, nb); v = a if a.max() > .45 else b; h = np.median(v); V.append(np.clip((v - h) / (max(v.max(), .3) - h + 1e-9), 0, 1) * min(1, (v.max() - h) / .25))
    cost = .5 * np.minimum(np.abs(D[:, None] - D[None]) / .05, 2.2); S = V[0] - .25 * np.abs(D) / .1; back = []
    for v in V[1:]: T = S[None] - cost; back.append(T.argmax(1)); S = T.max(1) + v
    j = int(S.argmax()); way = [j]
    for b in reversed(back): j = int(b[j]); way.append(j)
    return [(q + 3.5, round(float(D[j]), 3)) for q, j in zip(Q, way[::-1])]
def together(voice, sr, b, way=None):
    """how surely the syllables fall on the eighths, sixteenths or triplets of the steady pulse, from 0 to 1, when the voice follows the way of the band or not"""
    P, i0, i1 = b['beat'], *(int((b['down'] + x * b['beat']) * sr / HOP) for x in (b['inn'], min(b['out'], 4 * b['bars']))); t = np.arange(i0, min(i1, len(voice))) * HOP / sr; w = np.minimum(voice[i0:i0 + len(t)] / (np.percentile(voice, 98) + 1e-9), 1) ** 2; g = (t - b['down']) / P
    if way: g = g - np.interp(g, *zip(*way)) / P
    return max(float(abs((w * np.exp(2j * np.pi * m * g)).sum() / (w.sum() + 1e-9))) for m in (2, 3, 4))
def gain(voice, sr, b, way):
    """where the band is off the steady pulse: do the syllables there agree better with those before when they are moved along with the band? From -2 to 2"""
    P, i0, i1 = b['beat'], *(int((b['down'] + x * b['beat']) * sr / HOP) for x in (b['inn'], min(b['out'], 4 * b['bars']))); t = np.arange(i0, min(i1, len(voice))) * HOP / sr; w = np.minimum(voice[i0:i0 + len(t)] / (np.percentile(voice, 98) + 1e-9), 1) ** 2; g = (t - b['down']) / P
    off = np.interp(g, *zip(*way)); moved = np.abs(off) > .025; best = (0, 0.)
    if w[moved].sum() < .1 * w.sum(): return 0.
    for m in (2, 3, 4):
        turn = lambda x, k: (w[k] * np.exp(2j * np.pi * m * x[k])).sum() / (w[k].sum() + 1e-9); home = turn(g, ~moved) if w[~moved].sum() > .15 * w.sum() else 0; still, along = turn(g, moved), turn(g - off / P, moved)
        d = float(((along - still) * np.conj(home / abs(home))).real) if home else abs(along) - abs(still); size = (abs(home) if home else max(abs(still), abs(along))) * abs(1 - np.exp(2j * np.pi * m * off[moved].mean() / P))      # a sixteenth later is another sixteenth: that tells nothing
        if size > best[0]: best = (size, d)
    return best[1]
def notes(v, sr, a, b):
    """the sung pitch in 10 ms steps between two moments, nan where nobody sings"""
    y = v[int(a * sr):int(b * sr)]
    f, on, p = librosa.pyin(y, fmin=75, fmax=900, sr=sr, frame_length=1024, hop_length=160, resolution=.2); f = np.where(on & (p > .35), f, np.nan); return a + np.arange(len(f)) * 160 / sr, 12 * np.log2(f / 440) + 69
def fit(hi, lo, sung, r, mi):
    """how well every chord suits a stretch of the band and of the voice"""
    scale = {(r + d) % 12 for d in ([0, 2, 3, 5, 7, 8, 10] if mi else [0, 2, 4, 5, 7, 9, 11])}; out = {}; hn, ln = hi / (np.linalg.norm(hi) + 1e-9), lo / (lo.sum() + 1e-9); sn = sung / (sung.sum() + 1e-9)
    for root in range(12):
        for kd, iv in SHAPE.items():
            T = np.zeros(12); T[[(root + i) % 12 for i in iv]] = [1, .85, .9] + [.55] * (len(iv) - 3); T /= np.linalg.norm(T); tones = {(root + i) % 12 for i in iv}
            s = float(hn @ T) + .42 * float(ln[root]) + .10 * float(ln[(root + iv[1]) % 12] + ln[(root + iv[2]) % 12]) - COST[kd] - .10 * sum(t not in scale for t in tones)
            s += VOICE * sum(sn[t] for t in tones) - .9 * VOICE * sum(sn[(t + 1) % 12] for t in tones if (t + 1) % 12 not in tones); s += .03 if (root, kd) in ((r, 'm' if mi else 'M'),) else 0; out[(root, kd)] = s
    return out
def song(name, talk=True):
    S = f'{here}/stems/{name}'; old = S + '.blocks0.json'
    if not os.path.exists(old): shutil.copy(S + '.blocks.json', old)
    B = json.load(open(old)); J = json.load(open(S + '.beats.json')); beats, down = np.array(J['beats']), np.array(J['down'])
    x, sr = sf.read(S + '.band.flac', dtype='float32', always_2d=True); x = soxr.resample(x.mean(1), sr, 22050); f, tt, Z = ch.spectrum(x, 22050); c = ch.tuning(f, Z)
    hi = ch.chroma(f, Z, 160, 2200, c); lo = ch.chroma(f, Z, 40, 170, c); w = hi.sum(0); K = hi.sum(1) / w.sum() + .5 * lo.sum(1) / lo.sum()
    key = max(((np.corrcoef(np.roll(p, r), K)[0, 1], r, mi) for r in range(12) for mi, p in ((False, ch.MAJ), (True, ch.MIN)))); r, mi = key[1], key[2]; end = len(x) / 22050
    d, sr = sf.read(S + '.drums.flac', dtype='float32', always_2d=True); d = d.mean(1); kick, snare, allo = onsets(d, sr, 35, 120), onsets(d, sr, 900, 6000), onsets(d, sr, 30, 12000)
    v, sv = sf.read(S + '.vox.flac', dtype='float32', always_2d=True); says = onsets(v.mean(1), sv, 200, 6000); v = soxr.resample(v.mean(1), sv, 16000); groups = {}
    y, sy = sf.read(S + '.band.flac', dtype='float32', always_2d=True); others = onsets(soxr.resample(y.mean(1), sy, sr), sr, 60, 12000)
    for b in B:
        P, s0, kept = pulse(allo, sr, beats, b['a'] - .5, b['b'] + .3, b['beat']); k = round((b['down'] - s0) / P); b['P'], b['s'], b['kept'] = P, s0 + k * P, kept; w = sway(allo, sr, s0, P, b['a'] - .5, b['b'] + .3); b['drift'] = [round(float(z)) for z in w]
        q, m = notes(v, 16000, max(0, b['a'] - .6), min(len(v) / 16000, b['b'] + .8)); b['q'], b['m'] = (q - b['s']) / P, m - c / 100; groups.setdefault(b['text'], []).append(b)
    at = lambda b, q: b['s'] + q * b['P']
    def span(m, b, y, z): g = (tt >= at(b, y)) & (tt < at(b, z)); return m[:, g].sum(1) if g.any() else np.zeros(12)
    hit = lambda o, b, Q: float(np.mean([o[np.clip(int(at(b, i) * sr / HOP) + np.arange(-4, 5), 0, len(o) - 1)].max() for i in Q])) if len(Q) else 0.
    def sung(b, y, z):
        h = np.zeros(12); g = (b['q'] >= y) & (b['q'] < z) & ~np.isnan(b['m'])
        for p in b['m'][g]: j = int(round(p)); h[j % 12] += max(0, 1 - 2 * abs(p - j))
        return h
    far = lambda a, b: 1 - float(a @ b) / (np.linalg.norm(a) * np.linalg.norm(b) + 1e-9); out = []
    for text, G in groups.items():
        # where the words of each repeat stand against those of the first one
        lead = max(G, key=lambda b: (b['acc'] + b['kept'], b['b'] - b['a'])); lead['shift'] = 0; bars = lead['bars']
        for b in G:
            if b is lead: continue
            best = (-1, 0); on = ~np.isnan(lead['m'])
            for z in range(-6, 7):
                p = np.interp(lead['q'] + z, b['q'], np.where(np.isnan(b['m']), -99, b['m'])); hp = float((np.abs((p[on] - lead['m'][on] + 6) % 12 - 6) < .7).mean()) if on.any() else 0
                if hp > best[0]: best = (hp, z)
            b['shift'], b['same'] = best[1], round(best[0], 2)
        vote = []; team = [b for b in G if b is lead or b['same'] > .5]
        for one in range(-2, 3):
            e = 0; info = []
            for b in team:
                q0 = one + b['shift']; L = [q0 + 4 * i for i in range(bars + 1) if at(b, q0 + 4 * i) > 1 and at(b, q0 + 4 * i + 4) < end]; Q = np.array(L); down_ = (down - b['s']) / b['P']; near = down_[(down_ > q0 - 2) & (down_ < q0 + 4 * bars + 2)]
                chord = np.mean([max(fit(span(hi, b, q, q + 4), span(lo, b, q, q + 4), np.zeros(12), r, mi).values()) for q in L]); change = np.mean([far(span(hi, b, q - 2, q), span(hi, b, q, q + 2)) for q in L]); bass = np.mean([far(span(lo, b, q - 1, q), span(lo, b, q, q + 1)) for q in L])
                back = (hit(snare, b, Q + 1) + hit(snare, b, Q + 3) - hit(snare, b, Q) - hit(snare, b, Q + 2)) / (snare.mean() * 40 + 1e-9); boom = (hit(kick, b, Q) - .5 * hit(kick, b, Q + 1) - .5 * hit(kick, b, Q + 3)) / (kick.mean() * 40 + 1e-9); track = float(np.mean(np.abs((near - q0 + 2) % 4 - 2) < .3)) if len(near) else 0
                e += 7 * chord + 3 * change + 1.2 * bass + .5 * np.tanh(back) + .3 * np.tanh(boom) + .9 * track
            vote.append((e / len(team) - (.25 if abs(one) == 2 else 0), one))
        vote.sort(key=lambda z: -z[0]); one = vote[0][1]; sure = vote[0][0] - next((z[0] for z in vote[1:] if (z[1] - one) % 4), 0); H = []
        # which of the bars is the first one: the words begin at its start or a little before it
        begins, ends = (((lead['down'] + lead[z] * lead['beat']) - at(lead, one + lead['shift'])) / lead['P'] for z in ('inn', 'out')); bar = 0
        while begins - bar > 2.6: bar += 4
        while begins - bar < -3.2 and ends - bar + 4 <= 4 * bars + 6: bar -= 4
        one += bar
        if bars == 4 and ends - bar > 17.6: bars = 8             # four lines that take five bars or six: the rest of eight belongs to the band
        for i in range(2 * bars):                              # the chords, by half bars, of all repeats together
            h = l = u = 0
            for b in team: q = one + b['shift'] + 2 * i; hh, ll = span(hi, b, q + .1, q + 2), span(lo, b, q, q + 2); h = h + hh / (np.linalg.norm(hh) + 1e-9); l = l + ll / (ll.sum() + 1e-9); u = u + sung(b, q, q + 2)
            H.append(fit(h, l, u, r, mi))
        seq = []
        for i in range(0, len(H), 2):
            j = [i + 8 * z for z in range(-3, 4) if z and 0 <= i + 8 * z < len(H)]; X = [{z: H[i + g][z] + (.25 * np.mean([H[a + g][z] for a in j]) if j else 0) for z in H[i]} for g in (0, 1)]
            both = {z: X[0][z] + X[1][z] for z in X[0]}; whole = max(both, key=both.get); p, q = max(X[0], key=X[0].get), max(X[1], key=X[1].get); seq += [p, q] if p[0] != q[0] and X[0][p] + X[1][q] > both[whole] + .22 else [whole, whole]
        code = ''.join('0123456789ab'[(a - r) % 12] + kd for a, kd in seq); sign = lambda z: ch.N[z[0]] + ('' if z[1] == 'M' else z[1]); names = ' '.join(sign(seq[i]) + ('' if seq[i] == seq[i + 1] else '/' + sign(seq[i + 1])) for i in range(0, len(seq), 2))
        for b in team:
            first = one + b['shift']; P, s0 = b['P'], at(b, first); total = good = bad = 0; e = {z: b[z] for z in b if z not in ('q', 'm', 'P', 's', 'shift')}
            for i, (a, kd) in enumerate(seq): u = sung(b, first + 2 * i, first + 2 * i + 2); T = {(a + z) % 12 for z in SHAPE[kd]}; total += u.sum(); good += sum(u[z] for z in T); bad += sum(u[(z + 1) % 12] for z in T if (z + 1) % 12 not in T)
            e.update(bars=bars, down=round(s0, 4), beat=round(P, 5), bpm=round(60 / P, 2), inn=round((b['down'] + b['inn'] * b['beat'] - s0) / P, 2), out=round((b['down'] + b['out'] * b['beat'] - s0) / P, 2), moved=round((b['down'] - s0) / P, 2), kept=round(b['kept'], 2), line=round(float(sure), 2), chords=code, names=names, inside=round(float(good / (total + 1e-9)), 2), rubs=round(float(bad / (total + 1e-9)), 2))
            # A made song stumbles now and then or slows down. Where the voice goes with the band it will be put back on the beat, phrase by phrase.
            # Nobody sings against his own band, so a slow drift counts for him unless his syllables say otherwise. A leap may be the beat counter's mistake.
            way = path(allo, others, sr, s0, P, bars); far_ = max(abs(z) for _, z in way); leap = max(abs(y[1] - z[1]) for y, z in zip(way, way[1:])); alone, along = together(says, sv, e), together(says, sv, e, way)
            better = gain(says, sv, e, way); follows = far_ > .03 and (better > .1 or (leap < .035 and better > -.05)); e['gain'] = round(better, 2)
            e['tight'] = round(max(alone, along) if follows else alone, 2); e['stray'] = 0 if follows else round(far_ * 1000)
            if follows: e['way'] = way
            if b.get('split'): e['split'] = [round((b['down'] + z * b['beat'] - s0) / P, 2) for z in b['split']]
            out.append(e)
    out.sort(key=lambda e: e['down']); json.dump(out, open(S + '.blocks.json', 'w'), indent=1, ensure_ascii=False); json.dump(dict(name=name, key=r, minor=mi, sure=round(float(key[0]), 2), cents=round(c, 1), blocks=[dict(text=e['text'], chords=e['chords']) for e in out]), open(S + '.chords.json', 'w'), indent=1, ensure_ascii=False)
    if talk:
        print(f"{name}: {ch.N[r]} {'minor' if mi else 'major'} ({key[0]:.2f}) {c:+.0f} cents")
        for e in out: print(f"   {'hook ' if e['hook'] else 'verse'} {e['bars']} at {e['down']:6.2f} moved {e['moved']:5.2f} line {e['line']:5.2f} {e['bpm']:6.2f} bpm kept {e['kept']:.2f} {'goes with the band' if 'way' in e else 'band strays %3d ms' % e['stray']} tight {e['tight']:.2f} gain {e['gain']:5.2f} words {e['inn']:5.2f}..{e['out']:5.2f} acc {e['acc']:.2f} in chord {e['inside']:.2f} rubs {e['rubs']:.2f} {'same ' + str(e.get('same')) if e.get('same') else '':9s} {e['names']:46s} {e['text'][:26]}")
if __name__ == '__main__':
    for f in sorted(glob.glob(here + '/stems/*.fit.json')):
        name = os.path.basename(f)[:-9]
        if any(name.startswith(a) for a in sys.argv[1:]): song(name)

"""pack.py — puts the chosen blocks of every performer into an instrument file and writes engine/src/singers.inc.
cast.json: {id: {genres, bpm, level, key, minor, takes: [names], drop: ["text of a first line", ..], want: number of verses}}"""
import sys, os, json, glob, unicodedata, numpy as np, soundfile as sf, soxr, pathlib
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox'); repo = os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))); sys.path.insert(0, repo + '/tools/samples'); SR = 32000
from build_bank import write_mgi
from difflib import SequenceMatcher
def rms(x): return float(np.sqrt(np.mean(x ** 2) + 1e-12))
def cut(v, b):
    """the voice of one block at SR, its downbeat, and a sign for every sixteenth"""
    P, down = b['beat'], b['down']; sr = SR; at = lambda t: int(round(t * sr)); hop = sr // 200
    env = np.array([rms(v[max(0, k):k + hop]) for k in range(0, len(v), hop)]); loud = np.percentile(env[env > np.percentile(env, 60)], 80)
    # the true beginning and end of the voice around the words that were heard
    a = int((down + b['inn'] * P) * 200); lo = max(0, a - int(.22 * 200)); quiet = [k for k in range(a + 8, lo, -1) if k < len(env) and env[k] < .045 * loud]; begin = (quiet[0] if quiet else lo + int(np.argmin(env[lo:a + 1]))) / 200
    z = int((down + b['out'] * P) * 200); hi = min(len(env) - 1, z + int(.45 * 200)); quiet = [k for k in range(max(0, z - 12), hi) if env[k] < .045 * loud]; end = (quiet[0] if quiet else z + int(np.argmin(env[z:hi + 1])) if hi > z else z) / 200
    first = min(down, begin) - .012; last = end + .05; x = v[max(0, at(first)):at(last)].copy(); pad = max(0, -at(first)); x = np.concatenate([np.zeros(pad, 'float32'), x]); start = at(down) - at(first)
    g = np.ones(len(x), 'float32'); s = max(0, at(begin) - at(first)); f = int(.010 * sr); g[:max(0, s - f)] = 0; g[max(0, s - f):s] = np.linspace(0, 1, s - max(0, s - f)); t = int(.045 * sr); g[-t:] *= np.linspace(1, 0, t) ** .5; x *= g
    n = b['bars'] * 16; lev = []; hits = []
    y = x - np.convolve(x, np.ones(64) / 64, 'same'); q = P / 4 * sr
    for k in range(n):
        i0, i1 = int(start + k * q), int(start + (k + 1) * q); w = y[max(0, i0):max(0, min(i1, len(y)))]; lev.append(rms(w) if len(w) > 50 else 0.)
        pre = y[max(0, int(i0 - .5 * q)):max(1, int(i0 + .1 * q))]; hits.append(rms(w) > 1.45 * rms(pre) if len(w) > 50 and len(pre) > 50 else True)
    top = np.percentile([l for l in lev if l > 0] or [1], 90); marks = {int(np.floor((w['a'] * 1.0 - down) / P * 4 + .35)) for w in b['words']}; sign = ''
    for k in range(n):
        q_ = lev[k] / (top + 1e-9)
        if q_ < .07: sign += '.'
        elif k in marks or hits[k] or not sign or sign[-1] == '.': sign += 'abcdefghi'[int(np.clip(9 * q_ ** .6, 0, 8.9))]
        else: sign += '-'
    # the breath between the second line and the third: the quietest moment around the place where the words say it is
    mid = 0
    if b.get('split'):
        i0, i1 = (int((down + t * P) * 200) for t in (b['split'][0] - .25, b['split'][1] + .25)); part = env[i0:i1]
        if len(part) > 4:
            soft = np.convolve(part, np.ones(5) / 5, 'same'); k = int(np.argmin(soft + .02 * loud * np.abs(np.linspace(-1, 1, len(soft))))); mid = ((i0 + k) / 200 - down) / P if soft[k] < .22 * loud else 0
    if abs(mid - 2 * b['bars']) > .56 * b['bars']: mid = 0      # a breath somewhere else does not cut the words in two halves of the same length
    return x, start, (begin - down) / P, mid, (end - down) / P, sign
def melody(v, b, sign, key):
    """the notes that are sung, one sign for every sixteenth: a syllable has one note unless the voice really moves to another one"""
    import tune
    P, down, q = b['beat'], b['down'], b['beat'] / 4; w = v[max(0, int((down - .5) * SR)):int((down + 4 * b['bars'] * P + .5) * SR)]; t, m = tune.notes(soxr.resample(w, SR, 16000).astype('float32'), 16000, 0, len(w) / SR); t = t + max(0, down - .5) - down; own = []
    for k in range(len(sign)):
        g = (t >= k * q + .012) & (t < (k + 1) * q); x = m[g]; own.append(float(np.nanmedian(x)) if g.any() and (~np.isnan(x)).mean() > .4 else None)
    scale = {(key + d) % 12 for d in ([0, 2, 3, 5, 7, 8, 10] if b.get('minor') else [0, 2, 4, 5, 7, 9, 11])}; out = ['.'] * len(sign); now = None; abc = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz'; root = 60 + (key + 5) % 12 - 5 - 24
    def note(x):
        r = round(x); return min((c for c in (r - 1, r, r + 1) if c % 12 in scale), key=lambda c: abs(c - x) + (.0 if c == r else .28), default=r) if r % 12 not in scale else r
    k = 0
    while k < len(sign):
        if sign[k] == '.': now = None; k += 1; continue
        end = k + 1
        while end < len(sign) and sign[end] == '-': end += 1
        x = [own[i] for i in range(k, end)]; have = [z for z in x if z is not None]
        if not have: out[k] = '-' if now is not None else '.'; k = end; continue
        parts = [[k, [z for z in x[:1] if z is not None]]]
        for i in range(k + 1, end):
            z = own[i]; last = parts[-1][1]
            if z is not None and last and abs(z - np.median(last)) > .75 and i + 1 < end and own[i + 1] is not None and abs(own[i + 1] - z) < .75: parts.append([i, [z]])
            elif z is not None: last.append(z)
        for n, (i, z) in enumerate(parts):
            stop = parts[n + 1][0] if n + 1 < len(parts) else end
            if not z: z = have[:1]
            c = int(np.clip(note(float(np.median(z))) - root, 0, 51)); out[i] = abc[c]
            for j in range(i + 1, stop): out[j] = '-'
            now = c
        k = end
    return ''.join(out)
BOOK = {}
def plain(w): return ''.join(ch for ch in unicodedata.normalize('NFD', w.lower()) if ch.isalnum() and ord(ch) < 128)
def foreign(b):
    """Words that nobody wrote. The model now and then makes up a line of its own, and whatever it says there has no place in the app."""
    if not BOOK:
        for f in [repo + '/tools/voices/takes.json', *sorted(glob.glob(here + '/jobs*.json'))]:
            for j in json.load(open(f)) if os.path.exists(f) else []: BOOK.setdefault(j['id'], []).extend(l for l in j['lyrics'].split('\n') if l and l[0] != '[')
    L = BOOK[b['name'].rsplit('-', 1)[0]]; i = L.index(b['text']); want = [plain(w) for l in L[i:i + 4] for w in l.split()]; near = [plain(w) for l in L[max(0, i - 1):i + 5] for w in l.split()]
    a, z = b['down'] + (b['inn'] - .25) * b['beat'], b['down'] + (b['out'] + .1) * b['beat']; have = [plain(w['w']) for w in b['words'] if w['b'] > a and w['a'] < z]; out = []
    for op, i1, i2, j1, j2 in SequenceMatcher(None, want, have, autojunk=False).get_opcodes():
        if op in ('insert', 'replace') and (j2 - j1) - (i2 - i1) >= 3: out += [h for h in have[j1:j2] if max((SequenceMatcher(None, h, w).ratio() for w in near), default=0) < .7]
    return out
if __name__ == '__main__':
    RECIPE = []
    trial = '--trial' in sys.argv; home = here + '/sung' if trial else repo; banks = home + '/bank' if trial else repo + '/app/src/main/assets/bank'; cast = json.load(open(repo + '/tools/voices/cast.json')); cast.update(json.load(open(here + '/later.json')) if trial else {});      # --trial: with everybody who is still being tried out
    inc = []; stat = 0; only = [a for a in sys.argv[1:] if not a.startswith('--')]
    for who, c in cast.items():
        B = []
        for name in c['takes']:
            if not os.path.exists(f'{here}/stems/{name}.blocks.json'): continue
            W = json.load(open(f'{here}/stems/{name}.words.json')); H = json.load(open(f'{here}/stems/{name}.chords.json')) if c.get('sung') else None
            for i, b in enumerate(json.load(open(f'{here}/stems/{name}.blocks.json'))):
                b['words'] = W; b['chords'] = H['blocks'][i]['chords'] if H else ''
                if H: c['key'], c['minor'] = H['key'], H['minor']
                while b['inn'] > 2.6 and b['bars'] == 8: b['down'] += 4 * b['beat']; b['inn'] -= 4; b['out'] -= 4; b['split'] = [x - 4 for x in b['split']] if b.get('split') else None      # it began a bar later than the beat counter thought
                B.append(b)
        best = {}; worth = lambda b: b['acc'] - .08 * b['spread'] + .05 * min(1, b['sure'])
        for b in B:
            if c.get('sung'):
                run = [abs(z) for z in b.get('drift', [])]
                if b['text'] in c.get('drop', []) or b['bars'] not in (4, 8) or b['acc'] < c.get('acc', .78) or not run or sum(z > 40 for z in run) > .2 * len(run) or not -3.2 < b['inn'] < 2.7 or b['out'] > 4 * b['bars'] + 1.4: continue
                if b['text'] not in best or worth(b) > worth(best[b['text']]): best[b['text']] = b
                continue
            if b['text'] in c.get('drop', []) or b['bars'] not in ((c.get('bars', 4), 8) if b['hook'] else (c.get('bars', 4),)) or b['acc'] < c.get('acc', .8) or b['low'] < c.get('low', .45): continue
            if b['spread'] > (1.4 if b['bars'] == 4 else 4.4) or not -3 < b['inn'] < 2.2 or b['out'] > 4 * b['bars'] + 1.3 or b['steady'] < .6: continue
            if alien := foreign(b): print(f"{who}: {b['name']} left out, nobody wrote these words: {' '.join(alien)} ({b['text']})"); continue
            if b['text'] not in best or worth(b) > worth(best[b['text']]): best[b['text']] = b
        if not best: print(who + ': nothing usable yet'); pathlib.Path(banks + f'/vox_{who}.mgi').unlink(missing_ok=True); continue
        chosen = [b for b in best.values() if not b['hook']] + [b for b in best.values() if b['hook']]
        # the tempo of a performer is the one of most of his recordings; whatever is further than a small bend away stays out
        c['bpm'] = float(np.median([60 / b['beat'] for b in chosen])); chosen = [b for b in chosen if abs(np.log2(60 / b['beat'] / c['bpm'])) < .052]
        if c.get('sung'): chosen.sort(key=lambda b: (b['hook'], b['down']))
        taken = globals().setdefault('TAKEN', {}); taken[who] = [b['text'] for b in chosen]; where = globals().setdefault('WHERE', {}); where[who] = [(b['text'], b['name'], b['down'], b['beat'], b['bars'], b['inn'], b['out']) for b in chosen]; json.dump(where, open(here + '/chosen_takes.json', 'w'), ensure_ascii=False); RECIPE.extend(b['name'] for b in chosen); json.dump(taken, open(here + '/chosen.json', 'w'), ensure_ascii=False)
        V, zones, parts, rows = {}, [], [], []; at = 256
        for k, b in enumerate(chosen):
            n = b['name']
            if n not in V: v, sr = sf.read(f'{here}/stems/{n}.vox.flac', dtype='float32', always_2d=True); V[n] = soxr.resample(v.mean(1), sr, SR).astype('float32')
            x, start, i, m, o, sign = cut(V[n], b); e = np.array([rms(x[j:j + 1600]) for j in range(0, len(x), 1600)]); act = np.sqrt(np.mean(e[e > .12 * e.max()] ** 2)); x = x * (.11 / act); x = np.where(np.abs(x) > .7, np.sign(x) * (.7 + .28 * np.tanh((np.abs(x) - .7) / .28)), x)
            parts.append(x[:, None].astype('float32')); zones.append(dict(key_lo=k, key_hi=k, vel_lo=0, vel_hi=127, rr=0, rr_n=1, root=60, gain=1, block=k, start=0, length=len(x), loop=0, loop_len=0)); rows.append((at + start, b['beat'] * SR, i, m, o, b['bars'], 'h' if b['hook'] else 'v', sign, b['text'], b['name'], b.get('chords', '') if c.get('sung') else '', melody(V[n], {**b, 'minor': c.get('minor')}, sign, c['key']) if c.get('sung') else '')); at += len(x) + 256
        path = pathlib.Path(banks + f'/vox_{who}.mgi')
        if parts and (not only or who in only): write_mgi(path, SR, 1, zones, parts, 0.0, c.get('q', .3))
        size = path.stat().st_size if path.exists() else 0; stat += size
        print(f"{who}: {sum(r[6] == 'v' for r in rows)} verses, {sum(r[6] == 'h' for r in rows)} hooks, {at / SR:.0f} s, {size / 1e6:.2f} MB")
        for r in rows: print(f"   {r[6]} in {r[2]:5.2f} mid {r[3]:5.2f} out {r[4]:5.2f}  {r[9]:12s} {r[8][:44]:44s} {r[7]}")
        inc.append(f'{{"{who}", "vox_{who}", "{c["genres"]}", {c["bpm"]:.1f}f, {c.get("key", -1)}, {str(bool(c.get("minor", False))).lower()}, {c.get("level", 0):.1f}f, {{\n' + ''.join(f'    {{{r[0]}, {r[1]:.2f}f, {r[2]:.2f}f, {r[3]:.2f}f, {r[4]:.2f}f, {r[5]}, \'{r[6]}\', "{r[7]}"' + (f', "{r[10]}", "{r[11]}"' if r[10] else '') + '},\n' for r in rows) + '}},\n')
    if not trial:                                # the recipe of every recording a performer has words from
        book, J = {}, []
        for f in [repo + '/tools/voices/takes.json', *sorted(glob.glob(here + '/jobs*.json'))]:
            for j in json.load(open(f)) if os.path.exists(f) else []: book.update({f"{j['id']}-{z}": {**j, 'seeds': [z]} for z in j['seeds']})
        for n in sorted({r for r in RECIPE}): J.append({k: os.path.basename(v)[:-5] if k == 'reference' and v.endswith('.flac') else round(v, 2) if k == 'seconds' else v for k, v in book[n].items()})
        json.dump(J, open(repo + '/tools/voices/takes.json', 'w'), ensure_ascii=False, indent=1)
    open(home + '/engine/src/singers.inc', 'w').write('// Written by the voice tools: every performer and where the words are in the recording.\n' + ''.join(inc)); print(f'together {stat / 1e6:.1f} MB')

"""pack.py [--again] — puts the chosen blocks of every performer into an instrument file and writes engine/src/singers.inc.
cast.json: {id: {genres, bars, level, takes: [names], drop: ["text of a first line", ..], sung: true for a song}}
retire: first lines of published words that new songs do not use any more, because better ones have come

Whoever has been published stays exactly as he is, because a saved song keeps its words. When he learns something new, his old
entry ends with the generation that was published and another one begins: the same blocks in the same places, the new ones after them.
blocks.json remembers where every block was cut from. --again writes the instrument files even if nothing has changed."""
import sys, os, re, json, glob, hashlib, unicodedata, numpy as np, soundfile as sf, soxr, pathlib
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
    fade = .045
    if b.get('hold'): end = min(end, down + (4 * b['bars'] + 1) * P); fade = .3      # a last note that is held far into the next line dies away where that one begins
    first = min(down, begin) - .012; last = end + .05; x = v[max(0, at(first)):at(last)].copy(); pad = max(0, -at(first)); x = np.concatenate([np.zeros(pad, 'float32'), x]); start = at(down) - at(first)
    g = np.ones(len(x), 'float32'); s = max(0, at(begin) - at(first)); f = int(.010 * sr); g[:max(0, s - f)] = 0; g[max(0, s - f):s] = np.linspace(0, 1, s - max(0, s - f)); t = int(fade * sr); g[-t:] *= np.linspace(1, 0, t) ** .5; x *= g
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
def settle(v, b):
    """Where the recorded band left the steady beat and the voice went with it, every phrase goes back to its place. The cuts are in the pauses."""
    if not b.get('way'): return v, b
    P, down = b['beat'], b['down']; q, off = zip(*b['way']); late = lambda t: float(np.interp((t - down) / P, q, off)); hop = SR // 200; a, z = max(0, int((down + (b['inn'] - 1.5) * P) * 200)), int((down + (b['out'] + 2.5) * P) * 200)
    env = np.array([rms(v[k * hop:(k + 1) * hop]) if (k + 1) * hop <= len(v) else 0. for k in range(a, z)]); loud = np.percentile(env[env > np.percentile(env, 60)], 80); still = env < .07 * loud; cuts = [0]; k = 0
    while k < len(env):
        end = k
        while end < len(env) and still[end]: end += 1
        if end - k >= 8 and k: cuts.append(k + int(np.argmin(np.convolve(env[k:end], np.ones(3) / 3, 'same'))))
        k = max(end, k) + 1
    cuts = sorted(set(cuts + [len(env)])); out = v.copy(); out[a * hop:z * hop] = 0; f = SR // 100; words = [dict(w) for w in b['words']]
    for i, j in zip(cuts, cuts[1:]):
        if j - i < 4: continue
        s0, s1 = (a + i) * hop, (a + j) * hop; live = [k for k in range(i, j) if not still[k]]; mid = (a + (np.mean(live) if live else (i + j) / 2)) / 200; d = int(round(late(mid) * SR)); x = v[s0:s1 + f].copy(); g = np.ones(len(x), 'float32'); g[:f] = np.linspace(0, 1, f); g[-f:] = np.linspace(1, 0, f)[-len(g[-f:]):]
        to = s0 - d; x = (x * g)[max(0, -to):]; to = max(0, to); n = min(len(x), len(out) - to); out[to:to + n] += x[:n]
        for w, w0 in zip(words, b['words']):
            if s0 <= w0['a'] * SR < s1: w['a'], w['b'] = w0['a'] - d / SR, w0['b'] - d / SR
    m = lambda x: round(x - late(down + x * P) / P, 3)
    return out, {**b, 'inn': m(b['inn']), 'out': m(b['out']), 'split': [m(x) for x in b['split']] if b.get('split') else None, 'words': words}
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
from fit import norm as plain, parts as single
# Even one slurred word is too much when it sounds like one of these.
FOUL = re.compile(r'^(n[aei]g+[aeru]|fag|fuck|shit|bitch|cunt|whor|slut|rapi?[en]|nazi|hitler|kike|chink|gook|coon|tits|titties|dick|cock$|puss(y|ies)|ass(es|hole)?$|cum$|sex|porn|suicid|put[aoe]s?$|mierd|cono$|pendej|maric|jod(er|a)|verga|culo|caralh|porra$|fod[ae]|bucet|viad|merd|kurv|pic[aeou]$|kokot|mrd|zmrd|jeb|buzer|curak|hovn|prdel|cikan|scheis|fick|fotz|hure|salop|putain)')
def foreign(b):
    """Words that nobody wrote. The model now and then makes up a line of its own, and whatever it says there has no place in the app."""
    if not BOOK:
        for f in [repo + '/tools/voices/takes.json', *sorted(glob.glob(here + '/jobs*.json'))]:
            for j in json.load(open(f)) if os.path.exists(f) else []: BOOK.setdefault(j['id'], []).extend(l for l in j['lyrics'].split('\n') if l and l[0] != '[')
    L = BOOK[b['name'].rsplit('-', 1)[0]]; i = L.index(b['text']); want = [plain(w) for l in L[i:i + 4] for w in single(l) if plain(w)]; near = [plain(w) for l in L[max(0, i - 1):i + 5] for w in single(l) if plain(w)]
    a, z = b['down'] + (b['inn'] - .25) * b['beat'], b['down'] + (b['out'] + .1) * b['beat']; have = [plain(x) for w in b['words'] if w['b'] > a and w['a'] < z for x in single(w['w']) if plain(x)]; out = [h for h in have if FOUL.match(h) and h not in want]
    for op, i1, i2, j1, j2 in SequenceMatcher(None, want, have, autojunk=False).get_opcodes():
        if op in ('insert', 'replace') and (j2 - j1) - (i2 - i1) >= 3: out += [h for h in have[j1:j2] if len(h) > 2 and max((SequenceMatcher(None, h, w).ratio() for w in near), default=0) < .7]
    return out
RELEASED = 19                                                  # the last generation of the composer (compose.h) that people have

def book():
    """what stands in singers.inc now"""
    out = []
    for m in re.finditer(r'^\{"(\w+)", "vox_\w+", "([^"]*)", ([\d.]+)f, (-?\d+), (true|false), (-?[\d.]+)f, (\d+), (\d+), \{\n(.*?)^\}\},\n', open(repo + '/engine/src/singers.inc').read(), re.M | re.S):
        out.append(dict(id=m[1], genres=m[2], bpm=float(m[3]), key=int(m[4]), minor=m[5] == 'true', level=float(m[6]), since=int(m[7]), until=int(m[8]), lines=m[9].splitlines()))
    return out
def entry(e): return f'{{"{e["id"]}", "vox_{e["id"]}", "{e["genres"]}", {e["bpm"]:.1f}f, {e["key"]}, {str(e["minor"]).lower()}, {e["level"]:.1f}f, {e["since"]}, {e["until"]}, {{\n' + ''.join(l + '\n' for l in e['lines']) + '}},\n'
def line(r): return f"    {{{r['start']}, {r['beat']:.2f}f, {r['in']:.2f}f, {r['mid']:.2f}f, {r['out']:.2f}f, {r['bars']}, '{r['use']}', \"{r['words']}\"" + (f", \"{r['chords']}\", \"{r['tune']}\"" if r['chords'] else '') + '},'

def last(b):
    """the beat on which the last word begins"""
    return max((x for w in b['words'] if b['inn'] - .3 < (x := (w['a'] - b['down']) / b['beat']) < b['out'] - .1), default=0)
def halve(b, sung=True):
    """the first two of four lines rhyme, so they stand on their own"""
    b.update(bars=4, out=b['split'][0], split=None, chords=b['chords'][:16]); b['hold'] = sung and b['out'] > 4 * b['bars'] + 1.4; return b
def blocks_of(name, c, whole=False):
    """everything place.py found in a take, with its words and its chords"""
    f = f'{here}/stems/{name}'
    if not os.path.exists(f + '.blocks.json'): return []
    words = json.load(open(f + '.words.json')); harmony = json.load(open(f + '.chords.json')) if c.get('sung') else None; out = json.load(open(f + '.blocks.json'))
    for i, b in enumerate(out):
        b['words'] = words; b['chords'] = harmony['blocks'][i]['chords'] if harmony else ''
        if harmony: c['key'], c['minor'] = harmony['key'], harmony['minor']
        while b['inn'] > 2.6 and b['bars'] == 8 and not harmony:                    # it began a bar later than the beat counter thought
            b['down'] += 4 * b['beat']; b['inn'] -= 4; b['out'] -= 4; b['split'] = [x - 4 for x in b['split']] if b.get('split') else None
        b['hold'] = bool(c.get('sung')) and b['out'] > 4 * b['bars'] + 1.4
        # The last line may run out of the eight bars.
        if harmony and not whole and b['bars'] == 8 and last(b) >= 32.7 and b.get('split') and 8 < b['split'][0] < 16.7: halve(b)
    return out
def usable(who, c, b):
    """are these words clear, in time and at their place in the bar"""
    if b['text'] in c.get('drop', []): return False
    if c.get('sung'):
        run = [abs(z) for z in b.get('drift', [])]; steady = (b['stray'] <= 40 or b['tight'] >= (.2 if b['stray'] <= 60 else .3)) and b['inside'] >= .5 and b['rubs'] <= (.26 if b['inside'] >= .6 else .17) if 'stray' in b else run and sum(z > 40 for z in run) <= .2 * len(run)      # and on the chords that were found
        # A last note may be held far into the bar after the block, a last word may not begin there: it would be cut off.
        ok = b['bars'] in (4, 8) and b['acc'] >= c.get('acc', .78) and steady and -3.8 < b['inn'] < 2.7 and last(b) < 4 * b['bars'] + .7
    else:
        ok = b['bars'] in ((c.get('bars', 4), 8) if b['hook'] else (c.get('bars', 4),)) and b['acc'] >= c.get('acc', .8) and b['low'] >= c.get('low', .45)
        ok = ok and b['spread'] <= (1.4 if b['bars'] == 4 else 4.4) and -3 < b['inn'] < 2.2 and b['out'] <= 4 * b['bars'] + 1.3 and b['steady'] >= .6
    if ok and (alien := foreign(b)): print(f"{who}: {b['name']} left out, nobody wrote these words: {' '.join(alien)} ({b['text']})"); ok = False
    return ok
def choose(who, c, kept, bpm):
    """the best recording of every four lines that he does not have yet: verses first, then hooks; a song in its own order"""
    worth = lambda b: b['acc'] - .08 * b['spread'] + .05 * min(1, b['sure']); best = {}; have = {b['text'] for b in kept}
    for name in c['takes']:
        for b in blocks_of(name, c):
            if b['text'] not in have and usable(who, c, b) and (b['text'] not in best or worth(b) > worth(best[b['text']])): best[b['text']] = b
    out = [b for b in best.values() if not b['hook']] + [b for b in best.values() if b['hook']]
    # the tempo of a performer is the one of most of his recordings; whatever is further than a small bend away stays out
    if out and not bpm: bpm = float(np.median([60 / b['beat'] for b in out]))
    out = [b for b in out if abs(np.log2(60 / b['beat'] / bpm)) < .052]
    return (sorted(out, key=lambda b: (b['hook'], b['down'])) if c.get('sung') else out), bpm
def render(c, blocks):
    """the audio of his blocks, one after another, and what the engine has to know about each"""
    voices, zones, parts, rows, at = {}, [], [], [], 256
    for k, b in enumerate(blocks):
        n = b['name']
        if n not in voices: v, sr = sf.read(f'{here}/stems/{n}.vox.flac', dtype='float32', always_2d=True); voices[n] = soxr.resample(v.mean(1), sr, SR).astype('float32')
        v, b = settle(voices[n], b); x, start, i, m, o, sign = cut(v, b)
        # everybody equally loud while he speaks, and single shouts rounded off
        e = np.array([rms(x[j:j + 1600]) for j in range(0, len(x), 1600)]); x = x * (.11 / np.sqrt(np.mean(e[e > .12 * e.max()] ** 2))); x = np.where(np.abs(x) > .7, np.sign(x) * (.7 + .28 * np.tanh((np.abs(x) - .7) / .28)), x)
        parts.append(x[:, None].astype('float32')); zones.append(dict(key_lo=k, key_hi=k, vel_lo=0, vel_hi=127, rr=0, rr_n=1, root=60, gain=1, block=k, start=0, length=len(x), loop=0, loop_len=0))
        rows.append({'start': at + start, 'beat': b['beat'] * SR, 'in': i, 'mid': m, 'out': o, 'bars': b['bars'], 'use': 'h' if b['hook'] else 'v', 'words': sign, 'chords': b['chords'] if c.get('sung') else '',
                     'tune': melody(v, {**b, 'minor': c.get('minor')}, sign, c['key']) if c.get('sung') else ''}); at += len(x) + 256
    return zones, parts, rows

if __name__ == '__main__':
    banks = repo + '/app/src/main/assets/bank'; cast = json.load(open(repo + '/tools/voices/cast.json')); source = json.load(open(repo + '/tools/voices/blocks.json')); now = book(); done = []; total = 0
    published = [e for e in now if e['since'] <= RELEASED]; fresh = []
    for who, c in cast.items():
        was = next((e for e in published if e['id'] == who and e['until'] >= RELEASED), None); kept = []
        path = pathlib.Path(f'{banks}/vox_{who}.mgi'); files = [f'{here}/stems/{t}.{x}.json' for t in c['takes'] for x in ('blocks', 'words', 'chords')]
        # Whoever has not changed since the last time does not have to be cut again.
        memo = pathlib.Path(f'{here}/packed/{who}.json'); memo.parent.mkdir(exist_ok=True); sign = hashlib.sha1(repr([{k: v for k, v in c.items() if k not in ('genres', 'level')}, [os.path.getmtime(f) if os.path.exists(f) else 0 for f in files], open(__file__).read(), was and was['lines'], RELEASED]).encode()).hexdigest()
        old = json.load(open(memo)) if memo.exists() else {}
        if old.get('sign') == sign and path.exists() and path.stat().st_size == old['size'] and '--again' not in sys.argv:
            rows, blocks, more, bpm, seconds = old['rows'], old['blocks'], old['more'], old['bpm'], old['seconds']; c.update(old['tune']); kept = blocks[:len(blocks) - len(more)]; zones = parts = None
        else:
            for text, take, down, _, bars, *_ in source.get(who, [])[:len(was['lines'])] if was else []:
                b = next(b for b in blocks_of(take, c, True) if b['text'] == text and abs(b['down'] - down) < .002); kept.append(halve(b) if bars == 4 and b['bars'] == 8 else b)
            more, bpm = choose(who, c, [b for b in kept if b['text'] not in c.get('retire', [])], was and was['bpm']); blocks = kept + more
            if not blocks: print(who + ': nothing usable yet'); path.unlink(missing_ok=True); continue
            zones, parts, rows = render(c, blocks); seconds = sum(len(x) for x in parts) / SR
        # Words that retire stay in their place for the saved songs, and nobody chooses them any more.
        gone = [", '-', " in l for l in was['lines']] if was else []
        before = [line({**r, 'use': '-' if g else 'h' if b['hook'] else 'v'}) for r, b, g in zip(rows, kept, gone)]
        for r, b, g in zip(rows, kept, gone): r['use'] = '-' if g or b['text'] in c.get('retire', []) else r['use']
        e = dict(id=who, genres=c['genres'], bpm=bpm, key=c.get('key', -1) if c.get('sung') else -1, minor=bool(c.get('minor')), level=c.get('level', 0), since=RELEASED + 1, until=99, lines=[line(r) for r in rows])
        if was:
            if before != was['lines']: sys.exit(f'{who}: the blocks that people already have would change')
            same = e['lines'] == was['lines'] and e['genres'] == was['genres'] and abs(e['level'] - was['level']) < .05; was['until'] = 99 if same else RELEASED
            if same: e = was
        if e is not was: fresh.append(e)
        if parts and ('--again' in sys.argv or not path.exists() or not any(x['lines'] == e['lines'] for x in now if x['id'] == who)): write_mgi(path, SR, 1, zones, parts, 0.0, c.get('q', .3))
        source[who] = [[b['text'], b['name'], b['down'], b['beat'], b['bars'], b['inn'], b['out']] for b in blocks]; done += [b['name'] for b in blocks]; size = path.stat().st_size; total += size
        if parts: slim = lambda B: [{k: b[k] for k in ('text', 'name', 'down', 'beat', 'bars', 'inn', 'out', 'hook')} for b in B]; json.dump(dict(sign=sign, size=size, rows=rows, blocks=slim(blocks), more=slim(more), bpm=float(bpm), seconds=seconds, tune={k: c[k] for k in ('key', 'minor') if k in c}), open(memo, 'w'), default=lambda x: x.item())
        print(f"{who}: {sum(r['use'] == 'v' for r in rows)} verses, {sum(r['use'] == 'h' for r in rows)} hooks, {len(more)} new, {seconds:.0f} s, {size / 1e6:.2f} MB")
        for r, b in zip(rows, blocks): print(f"   {r['use']} in {r['in']:5.2f} mid {r['mid']:5.2f} out {r['out']:5.2f}  {b['name']:12s} {b['text'][:44]:44s} {r['words']}")
    # the recipe of every recording that somebody has words from
    recipe = {}
    for f in [repo + '/tools/voices/takes.json', *sorted(glob.glob(here + '/jobs*.json'))]:
        for j in json.load(open(f)) if os.path.exists(f) else []: recipe.update({f"{j['id']}-{z}": {**j, 'seeds': [z]} for z in j['seeds']})
    tidy = lambda k, v: os.path.basename(v)[:-5] if k == 'reference' and v.endswith('.flac') else round(v, 2) if k == 'seconds' else v
    json.dump([{k: tidy(k, v) for k, v in recipe[n].items()} for n in sorted(set(done))], open(repo + '/tools/voices/takes.json', 'w'), ensure_ascii=False, indent=1)
    open(repo + '/tools/voices/blocks.json', 'w').write('{\n' + ',\n'.join(f' "{who}": [\n  ' + ',\n  '.join(json.dumps(b, ensure_ascii=False) for b in B) + '\n ]' for who, B in source.items() if who in cast) + '\n}\n')
    open(repo + '/engine/src/singers.inc', 'w').write('// Written by the voice tools: every performer and where the words are in the recording.\n' + ''.join(entry(e) for e in published + fresh)); print(f'together {total / 1e6:.1f} MB')

"""level.py [GENRES] [--seeds=1-6,8] [--write] — how far the voice stands in front of the band in our songs, against recordings of the genre"""
import sys, os, json, subprocess, tempfile, numpy as np, soundfile as sf
from concurrent.futures import ThreadPoolExecutor
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox'); repo = os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))); MG = here + '/build/mgen'
SHARE = json.load(open(repo + '/.local/124/voice-share.json')); INC = repo + '/engine/src/microphones.inc'
import re
now = {m[0]: float(m[1]) for m in re.findall(r'\{"(\w+)", (-?[\d.]+)f?\}', open(INC).read())}
opt = dict(a[2:].split('=') for a in sys.argv[1:] if a.startswith('--') and '=' in a); seeds = [s for a in opt.get('seeds', '1-6').split(',') for s in range(int(a.split('-')[0]), int(a.split('-')[-1]) + 1)]
want = [a for a in sys.argv[1:] if not a.startswith('--')] or sorted({g for m in re.findall(r'^\{"\w+", "vox_\w+", "([\w \-]+)"', open(repo + '/engine/src/singers.inc').read(), re.M) for g in m.split() if g != '-'})
def goal(g):
    """the middle of the recordings, a little louder for the speaker of a phone. Where half of them have no singer it says nothing about those that have"""
    sung, level, _ = SHARE.get(g, [1, -5, 1])
    if sung <= .5: return -2.5 if g in ('swing', 'bigband', 'jazz', 'jazzballad', 'dixieland') else -5.0
    return float(np.clip(level + 1.2, -6.2, 3.0 if g == 'opera' else 0.0))      # nobody has a microphone in an opera, and everybody hears him
def render(g, seed, solo, out): subprocess.run(["nice", "-n", "8", MG, '--bank', repo + '/app/src/main/assets/bank', '--styles', g, '--seed', str(seed), '--sec', '75', '--sr', '32000', '--solo', solo, '--out', out], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
def one(a):
    g, seed = a
    with tempfile.TemporaryDirectory() as d:
        render(g, seed, '17', d + '/v.wav'); render(g, seed, ','.join(map(str, range(17))), d + '/b.wav'); v, sr = sf.read(d + '/v.wav', dtype='float32'); b, _ = sf.read(d + '/b.wav', dtype='float32')
    v, b = v.mean(1), b.mean(1); h = sr * 2 // 5; k = min(len(v), len(b)) // h; e = lambda x: np.sqrt((x[:k * h].reshape(k, h) ** 2).mean(1)) + 1e-9; V, B = e(v), e(b)
    if V.max() < 1e-4: return None
    on = V > .15 * np.percentile(V, 95); return 20 * np.log10(np.median(V[on] / B[on])), on.mean()
jobs = [(g, s) for g in want for s in seeds]
with ThreadPoolExecutor(2) as ex: R = list(ex.map(one, jobs))
for g in want:
    r = [x for (q, _), x in zip(jobs, R) if q == g and x]
    if not r: print(f'{g:16s} nobody performs'); continue
    m = float(np.median([x[0] for x in r])); set_ = now.get(g, 0) + goal(g) - m; print(f'{g:16s} voice {m:5.1f} dB ({min(x[0] for x in r):.1f} to {max(x[0] for x in r):.1f}), recordings {SHARE.get(g, [0, 0, 0])[1]:5.1f}, wanted {goal(g):5.1f}, level {now.get(g, 0):+.1f} -> {set_:+.1f}, sounds {100 * np.mean([x[1] for x in r]):.0f} % of the time, {len(r)} songs'); now[g] = round(set_, 1)
if '--write' in sys.argv: open(INC, 'w').write('// Measured by tools/voices/level.py: what brings the voice to its place in every genre.\n' + ''.join(f'{{"{g}", {v:.1f}f}},\n' for g, v in sorted(now.items()))); print('written')

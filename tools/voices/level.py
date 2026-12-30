"""level.py [GENRES] [--seeds=1-6,8] [--write] — how far the voice stands in front of the band in our songs, against recordings of the genre"""
import sys, os, json, subprocess, tempfile, numpy as np, soundfile as sf
from concurrent.futures import ThreadPoolExecutor
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox'); repo = os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))); MG = here + '/build/mgen'
STANDS = json.load(open(repo + '/.local/124/voice-stands.json')); INC = repo + '/engine/src/microphones.inc'
import re
now = {m[0]: float(m[1]) for m in re.findall(r'\{"(\w+)", (-?[\d.]+)f?\}', open(INC).read())}
opt = dict(a[2:].split('=') for a in sys.argv[1:] if a.startswith('--') and '=' in a); seeds = [s for a in opt.get('seeds', '1-6').split(',') for s in range(int(a.split('-')[0]), int(a.split('-')[-1]) + 1)]
want = [a for a in sys.argv[1:] if not a.startswith('--')] or sorted({g for m in re.findall(r'^\{"\w+", "vox_\w+", "([\w \-]+)"', open(repo + '/engine/src/singers.inc').read(), re.M) for g in m.split() if g != '-'})
LIKE = dict(bigband='swing', dixieland='swing', jazz='swing', jazzballad='swing', dub='reggae', polka='folk')      # hardly anybody sings on their recordings
def goal(g):
    """the middle of the recordings: how loud the voice is next to the band while it sounds, and the same between 300 Hz and 4 kHz, where words are understood"""
    return np.array(STANDS.get(g) or STANDS.get(LIKE.get(g, ''), [-2, 5]))[:2]
def render(g, seed, solo, out): subprocess.run(["nice", "-n", "8", MG, '--bank', repo + '/app/src/main/assets/bank', '--styles', g, '--seed', str(seed), '--sec', '75', '--sr', '32000', '--solo', solo, '--out', out], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
def frames(x, sr):
    """every 85 ms: loudness up to 7.3 kHz, where the separated voices of the recordings end, and power in the band of speech"""
    n = int(round(8192 * sr / 48000)) // 2 * 2; at = (np.arange(int((len(x) - n) / (4096 * sr / 48000)) + 1) * 4096 * sr / 48000).astype(int); f = np.fft.rfftfreq(n, 1 / sr)
    p = np.abs(np.fft.rfft(np.stack([x[i:i + n] for i in at]) * np.hanning(n), axis=1)) ** 2; k = np.where(f < 38, (f / 38) ** 4, 1) * (1 + (1.585 * f / 1500) ** 2) / (1 + (f / 1500) ** 2) * (f < 7300)
    return (p * k).sum(1), p[:, (f >= 300) & (f < 4000)].sum(1)
def stands(v, b, sr):
    """also for a recording: v is its separated voice, b everything else"""
    (V, VM), (B, BM) = frames(v, sr), frames(b, sr); on = V > .0032 * np.sort(V)[len(V) * 95 // 100]
    return 10 * np.log10(V[on].sum() / B[on].sum()), 10 * np.log10(VM[on].sum() / BM[on].sum()), on.mean()
def one(a):
    g, seed = a
    with tempfile.TemporaryDirectory() as d:
        render(g, seed, '17', d + '/v.wav'); render(g, seed, ','.join(map(str, range(17))), d + '/b.wav'); v, sr = sf.read(d + '/v.wav', dtype='float32'); b, _ = sf.read(d + '/b.wav', dtype='float32')
    k = min(len(v), len(b)); v, b = v[:k].mean(1), b[:k].mean(1)
    return None if np.abs(v).max() < 1e-4 else stands(v, b, sr)
jobs = [(g, s) for g in want for s in seeds]
with ThreadPoolExecutor(2) as ex: R = list(ex.map(one, jobs))
for g in want:
    r = [x for (q, _), x in zip(jobs, R) if q == g and x]
    if not r: print(f'{g:16s} nobody performs'); continue
    m, want_ = np.median([x[:2] for x in r], axis=0), goal(g); set_ = now.get(g, 0) + .75 * float((want_ - m).mean() - .5)      # not quite, every recording is different
    print(f'{g:16s} voice {m[0]:5.1f} dB, in the band of speech {m[1]:5.1f}, recordings {want_[0]:5.1f} and {want_[1]:5.1f}, level {now.get(g, 0):+.1f} -> {set_:+.1f}, sounds {100 * np.mean([x[2] for x in r]):.0f} % of the time, {len(r)} songs'); now[g] = round(set_, 1)
if '--write' in sys.argv: open(INC, 'w').write('// Measured by tools/voices/level.py: what brings the voice to its place in every genre.\n' + ''.join(f'{{"{g}", {v:.1f}f}},\n' for g, v in sorted(now.items()))); print('written')

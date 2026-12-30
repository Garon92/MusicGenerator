"""agree.py STYLE:SEED[:SEC] … | stems NAME … — does the singer sing what the band plays? For every shift of the voice in semitones: how much of the band's sound is on the notes that are sung.
In tune: the highest value is at 0 and the neighbours are low."""
import sys, os, subprocess, numpy as np, soundfile as sf, soxr, warnings; warnings.filterwarnings('ignore')
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox'); repo = os.path.dirname(os.path.dirname(here)); import chords as ch, tune
def profile(v, b, sr):
    v = soxr.resample(v, sr, 16000); b = soxr.resample(b, sr, 22050); f, tt, Z = ch.spectrum(b, 22050); C = ch.chroma(f, Z, 130, 2200, 2); C = C / (C.sum(0) + 1e-6)
    q, m = tune.notes(v.astype('float32'), 16000, 0, len(v) / 16000); on = ~np.isnan(m); q, m = q[on], m[on]
    # only notes that are held: glides belong to no chord
    held = np.array([np.nanmax(m[max(0, i - 4):i + 5]) - np.nanmin(m[max(0, i - 4):i + 5]) < .8 for i in range(len(m))]); q, m = q[held], m[held]; j = np.clip(np.searchsorted(tt, q), 0, len(tt) - 1)
    return [float(C[(np.round(m).astype(int) + d) % 12, j].mean() * 12) for d in range(-6, 7)], float(np.median((m - np.round(m))) * 100), len(m) / 100
def show(name, P): print(f"{name:14s} " + ' '.join(f'{x:4.2f}' for x in P[0]) + f"   best at {int(np.argmax(P[0])) - 6:+d}, voice {P[1]:+.0f} cents, {P[2]:.0f} s of notes", flush=True)
if __name__ == '__main__':
    print(' ' * 15 + ' '.join(f'{d:+4d}' for d in range(-6, 7)))
    if sys.argv[1] == 'stems':
        for n in sys.argv[2:]: v, sr = sf.read(f'{here}/stems/{n}.vox.flac', dtype='float32', always_2d=True); b, _ = sf.read(f'{here}/stems/{n}.band.flac', dtype='float32', always_2d=True); show(n, profile(v.mean(1), b.mean(1), sr))
    else:
        for a in sys.argv[1:]:
            st, seed, *rest = a.split(':'); sec = rest[0] if rest else '110'; W = []
            for part in ('17', '5,6,7,8,9,10,11,12'):
                o = f'{here}/agree-{os.getpid()}.wav'; subprocess.run(['nice', '-n', '8', here + '/build/mgen', '--bank', repo + '/app/src/main/assets/bank', '--styles', st, '--seed', seed, '--sec', sec, '--sr', '44100', '--solo', part, '--out', o], capture_output=True); x, sr = sf.read(o, dtype='float32', always_2d=True); os.remove(o); W.append(x.mean(1))
            show(f'{st} {seed}', profile(W[0], W[1], sr))

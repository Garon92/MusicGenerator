"""Numbers about rendered music: loudness, peaks, tonal balance against a reference curve, stereo, silence."""
import sys, glob, os
import numpy as np, soundfile as sf, pyloudnorm as pyln
BANDS = [(20, 60), (60, 120), (120, 250), (250, 500), (500, 1000), (1000, 2000), (2000, 4000), (4000, 8000), (8000, 16000)]
# Average long-term spectrum of commercial music (dB per octave band, relative to 250-500 Hz), after Pestana et al.
REF = [-1.5, 3.0, 2.0, 0, -2.0, -4.0, -6.5, -9.5, -14.0]
def measure(p):
    x, sr = sf.read(p, always_2d=True)
    lufs = pyln.Meter(sr).integrated_loudness(x)
    m = x.mean(1); n = 8192
    f = np.fft.rfftfreq(n, 1 / sr)
    S = np.mean([np.abs(np.fft.rfft(m[i:i + n] * np.hanning(n))) ** 2 for i in range(0, len(m) - n, n)], 0)
    b = np.array([10 * np.log10(S[(f >= a) & (f < c)].sum() + 1e-12) for a, c in BANDS])
    b -= b[1:6].mean() - np.mean(REF[1:6])
    w = int(0.05 * sr)
    e = np.sqrt(np.mean(m[: len(m) // w * w].reshape(-1, w) ** 2, 1))
    quiet = e < 10 ** (-50 / 20)
    run = best = 0
    for q in quiet[10:]:
        run = run + 1 if q else 0; best = max(best, run)
    st = np.array([20 * np.log10(np.sqrt(np.mean(m[i:i + 3 * sr] ** 2)) + 1e-9) for i in range(0, len(m) - 3 * sr, sr)])
    corr = float(np.corrcoef(x[:, 0], x[:, 1])[0, 1])
    d = np.abs(np.diff(x, axis=0)).max()
    return lufs, np.abs(x).max(), b, best * 0.05, corr, np.percentile(st, 95) - np.percentile(st, 10), d
if __name__ == "__main__":
    print(f"{'':24s} LUFS  peak | odchylka od obvyklého spektra (dB): 20 60 120 250 500 1k 2k 4k 8k | ticho  stereo  dynamika skok")
    for f in [g for a in sys.argv[1:] for g in sorted(glob.glob(a))]:
        l, pk, b, q, c, dyn, d = measure(f)
        print(f"{os.path.basename(f):24s} {l:5.1f} {pk:.2f} | " + " ".join(f"{v:+5.1f}" for v in b - np.array(REF)) + f" | {q:.2f} s  {c:.2f}  {dyn:.1f} dB  {d:.2f}")

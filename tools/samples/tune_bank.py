"""Corrects the tuning of recorded notes: measures every zone of the pitched banks and writes its true root key.

Usage: tune_bank.py app/src/main/assets/bank [--write]
"""
import io, os, struct, sys
import numpy as np, soundfile as sf
PEAK = {"glock", "tubular", "kalimba", "marimba", "vibes", "steelpan"}          # bars and pans: follow the strongest partial, not the period
def deviation(x, sr, f0, peak):
    a = int(0.12 * sr); y = x[a:a + int(0.9 * sr)]
    if len(y) < 0.12 * sr: y = x[int(0.03 * sr):]
    if len(y) < 2048: return None
    n = 1 << 19
    if peak:
        S = np.abs(np.fft.rfft(y * np.hanning(len(y)), n)); f = np.fft.rfftfreq(n, 1 / sr)
        w = (f > f0 * 2 ** (-0.9 / 12)) & (f < f0 * 2 ** (0.9 / 12)); k = np.argmax(np.where(w, S, 0))
        if S[k] < 0.05 * S.max(): return None
        return 1200 * np.log2(f[k] / f0)
    S = np.abs(np.fft.rfft(y - y.mean(), n)) ** 2; r = np.fft.irfft(S)[: len(y)]; r /= np.maximum(1, len(y) - np.arange(len(y))); r /= r[0]
    T = sr / f0; m = max(1, int(0.012 * sr / T)); lo, hi = int(m * T * 2 ** (-0.8 / 12)), int(np.ceil(m * T * 2 ** (0.8 / 12)))
    if hi + 2 >= len(r) // 2: return None
    k = lo + int(np.argmax(r[lo:hi + 1]))
    if r[k] < 0.6 or k in (lo, hi): return None
    a, b, c = r[k - 1], r[k], r[k + 1]; k = k + 0.5 * (a - c) / (a - 2 * b + c)
    return 1200 * np.log2(m * sr / k / f0)
d = sys.argv[1]; write = "--write" in sys.argv
for name in sorted(os.listdir(d)):
    b = name[:-4]
    if b.startswith("kit_") or b in ("perc", "orch_perc", "timpani", "piano"): continue   # drums; a piano is stretched on purpose
    raw = bytearray(open(f"{d}/{name}", "rb").read())
    magic, ver, sr, ch, total, nz, lead = struct.unpack_from("<4sIIIIIf", raw, 0)
    off = 28 + 32 * nz; size, = struct.unpack_from("<I", raw, off)
    x, _ = sf.read(io.BytesIO(bytes(raw[off + 4:off + 4 + size])), dtype="float32", always_2d=True); x = x.mean(1)
    out = []
    for i in range(nz):
        p = 28 + 32 * i; v = list(struct.unpack_from("<BBBBBBHffIIII", raw, p))
        if v[6]: continue  # Unpitched release noises and muted strokes.
        c = deviation(x[v[9]:v[9] + v[10]], sr, 440 * 2 ** ((v[7] - 69) / 12), b in PEAK)
        if c is None or abs(c) < 4 or abs(c) > 45: continue
        out.append(f"{v[7]:.0f}:{c:+.0f}"); v[7] += c / 100
        struct.pack_into("<BBBBBBHffIIII", raw, p, *v)
    if out: print(f"{b:14s} {len(out)}/{nz}: " + " ".join(out[:18]))
    if write and out: open(f"{d}/{name}", "wb").write(raw)

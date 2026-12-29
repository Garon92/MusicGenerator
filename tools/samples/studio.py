"""Two kits as they leave a studio, made from the same strokes as kit_rock and kit_jazz.

On released rock records a kick starts with a click, drops to a deep note that lasts a fifth of a second and has
nothing in between; a snare cracks and is gone; cymbals have no body at all, because the microphones above the kit
are cut. SHAPES holds that difference between separated records and our own strokes: decibels for six bands
(edges below) in four stretches of time after the stick lands.
"""
import numpy as np
from scipy.signal import butter, sosfilt

EDGES = (110, 250, 700, 2000, 5000)          # Hz between the bands
TIMES = (0.006, 0.024, 0.075, 0.180)         # s, the middle of 0-10, 10-40, 40-120 and 120-250 ms

SHAPES = {
    "kit_loud": {
        "kick": dict(gain=[[-3, -1, -2, 6, 9, 1], [4, 8, -6, 0, 4, 3], [0, 4, -6, -5, 2, 2], [0, 8, -5, -2, 1, 0]], boom=(54, 0.85, 0.085), click=0.3),
        "snare": dict(gain=[[-5, 3, 3, -3, 5, 1], [-18, 1, -16, -11, -8, -4], [-8, 0, -13, -11, -12, -6], [-4, 2, -11, -13, -10, -4]]),
        "rim": dict(gain=[[-5, 3, 3, -3, 5, 1], [-16, 1, -14, -10, -8, -4], [-8, 0, -12, -10, -11, -6], [-4, 2, -11, -12, -10, -4]]),
        "tom1": dict(gain=[[0, 0, -2, 2, 6, 5], [2, 2, -4, -3, 0, 0], [2, 2, -5, -5, -3, -3], [0, 0, -6, -6, -4, -4]]),
        "tom2": dict(gain=[[0, 0, -2, 2, 6, 5], [2, 2, -4, -3, 0, 0], [2, 2, -5, -5, -3, -3], [0, 0, -6, -6, -4, -4]]),
        "tom3": dict(gain=[[0, 0, -2, 2, 7, 6], [2, 2, -5, -4, 0, 0], [2, 1, -6, -6, -3, -3], [0, 0, -7, -7, -4, -4]]),
        "hat": dict(cut=900), "pedal": dict(cut=900), "half": dict(cut=1100), "open": dict(cut=1300),
        "crash": dict(cut=2000), "crash2": dict(cut=1500), "ride": dict(cut=900), "bell": dict(cut=700),
    },
    "kit_studio": {
        "kick": dict(gain=[[-2, 1, 1, -1, -1, -3], [1, 11, -10, -7, -3, 1], [0, 2, -11, -13, -7, -1], [-2, 6, -8, -11, 2, 5]], boom=(54, 0.68, 0.07), click=0.05),
        "snare": dict(gain=[[-6, -2, -2, -3, 9, 11], [-4, 9, -11, -3, 2, 3], [0, 6, -11, -8, -6, -2], [0, 9, -4, -5, -3, 2]]),
        "rim": dict(gain=[[-6, -2, -1, -2, 6, 8], [-4, 7, -9, -3, 2, 2], [0, 5, -10, -8, -6, -2], [0, 7, -4, -5, -3, 1]]),
        "tom1": dict(gain=[[0, 0, -1, 1, 5, 4], [2, 2, -4, -3, 0, 0], [2, 2, -5, -5, -3, -3], [0, 0, -5, -5, -4, -4]]),
        "tom2": dict(gain=[[0, 0, -1, 1, 5, 4], [2, 2, -4, -3, 0, 0], [2, 2, -5, -5, -3, -3], [0, 0, -5, -5, -4, -4]]),
        "tom3": dict(gain=[[0, 0, -1, 1, 5, 4], [2, 2, -5, -4, 0, 0], [2, 1, -6, -6, -3, -3], [0, 0, -6, -6, -4, -4]]),
        "hat": dict(cut=700), "pedal": dict(cut=700), "half": dict(cut=800), "open": dict(cut=900),
        "crash": dict(cut=1100), "crash2": dict(cut=1000), "ride": dict(cut=600), "bell": dict(cut=500),
    },
}


def split(x, sr):
    """Six bands that add up to the stroke again (fourth-order crossovers, no ringing before the attack)."""
    bands, rest = [], x
    for hz in EDGES:
        low = butter(2, hz / (sr / 2), "low", output="sos")
        high = butter(2, hz / (sr / 2), "high", output="sos")
        bands.append(sosfilt(low, sosfilt(low, rest, axis=0), axis=0))
        rest = sosfilt(high, sosfilt(high, rest, axis=0), axis=0)
    return bands + [rest]


def shape(kit, voice, x, sr, seed=0):
    s = SHAPES.get(kit, {}).get(voice)
    if not s:
        return x
    n = len(x)
    if "cut" in s:
        sos = butter(2, s["cut"] / (sr / 2), "high", output="sos")
        return sosfilt(sos, x, axis=0).astype(np.float32)
    t = np.arange(n) / sr
    hit = int(np.argmax(np.abs(x).max(axis=1) > 0.25 * np.abs(x).max())) / sr
    after = np.maximum(t - hit, 1e-4)
    out = np.zeros_like(x, dtype=np.float64)
    for band, gains in zip(split(x, sr), np.array(s["gain"], float).T):
        out += band * (10 ** (np.interp(np.log(after), np.log(TIMES), gains) / 20))[:, None]
    peak = float(np.abs(x).max())
    r = np.random.default_rng(1000 + seed)
    if "boom" in s:
        hz, level, length = s["boom"]
        hz *= r.uniform(0.96, 1.04)
        level *= r.uniform(0.85, 1.1)
        sweep = hz * (1 + 1.6 * np.exp(-after / 0.007))
        tone = np.sin(2 * np.pi * np.cumsum(sweep) / sr) * np.minimum(1, after / 0.004) * np.exp(-after / length)
        out += (tone * (t >= hit) * level * peak)[:, None]
    if "click" in s:
        noise = r.standard_normal((n, 1)) * np.exp(-after / 0.0022)[:, None] * (t >= hit)[:, None]
        noise = sosfilt(butter(2, [2600 / (sr / 2), 9000 / (sr / 2)], "band", output="sos"), noise, axis=0)
        out += noise * (s["click"] * peak / max(1e-6, np.abs(noise).max()))
    return out.astype(np.float32)

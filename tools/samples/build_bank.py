#!/usr/bin/env python3
"""Builds the app's bank from openly licensed recordings and offline models.

    python3 build_bank.py --cache <folder> --out <app assets/bank> [name ...]

Each instrument becomes one `.mgi` file: a table of zones and a single Ogg Vorbis stream with all its
samples one after another. The recordings themselves are downloaded into the cache and never committed.
Needs numpy, scipy, soundfile and soxr.
"""
import argparse, json, math, re, struct, subprocess, sys, urllib.parse, urllib.request
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path

import numpy as np
import soundfile as sf
import soxr
from scipy.signal import butter, sosfilt, fftconvolve

import manifest as M
import studio
import world

NOTE = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}
UA = {"User-Agent": "sample-bank-builder"}


def note_number(text):
    m = re.fullmatch(r"([A-Ga-g])(#|b|s)?(-?\d)", text)
    return NOTE[m[1].lower()] + {"#": 1, "s": 1, "b": -1, None: 0}[m[2]] + 12 * (int(m[3]) + 1)


# ---------------------------------------------------------------- downloading

def tree(cache, name):
    src = M.SOURCES[name]
    if "files" in src:
        return src["files"]
    listing = cache / f"{name}.json"
    if not listing.exists():
        if "archive" in src:
            folder = cache / name
            folder.mkdir(parents=True, exist_ok=True)
            packed = cache / f"{name}.7z"
            packed.write_bytes(urllib.request.urlopen(urllib.request.Request(src["archive"], headers=UA), timeout=300).read())
            subprocess.run(["bsdtar", "-xf", str(packed), "-C", str(folder)], check=True)
            files = [str(p.relative_to(folder)) for p in folder.rglob("*") if p.is_file()]
        else:
            url = f"https://api.github.com/repos/{src['repo']}/git/trees/HEAD?recursive=1"
            data = json.load(urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=60))
            files = [t["path"] for t in data["tree"] if t["type"] == "blob"]
        listing.write_text(json.dumps(files))
    return json.loads(listing.read_text())


def fetch(cache, name, path):
    dst = cache / name / path
    if dst.exists() and dst.stat().st_size > 0:
        return dst
    dst.parent.mkdir(parents=True, exist_ok=True)
    src = M.SOURCES[name]
    url = f"https://raw.githubusercontent.com/{src['repo']}/{src.get('rev', 'HEAD')}/{urllib.parse.quote(path)}"
    for attempt in range(4):
        try:
            data = urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=60).read()
            tmp = dst.with_suffix(dst.suffix + ".part")
            tmp.write_bytes(data)
            tmp.rename(dst)
            return dst
        except Exception as e:
            err = e
    raise RuntimeError(f"{url}: {err}")


def fetch_all(cache, wanted):
    with ThreadPoolExecutor(16) as ex:
        return list(ex.map(lambda w: fetch(cache, *w), wanted))


# ---------------------------------------------------------------- signal helpers

def load(path, stereo, sr):
    x, rate = sf.read(path, dtype="float32", always_2d=True)
    if x.shape[1] > 2:
        x = x[:, :2]
    if stereo and x.shape[1] == 1:
        x = np.repeat(x, 2, axis=1)
    if not stereo and x.shape[1] == 2:
        x = x.mean(axis=1, keepdims=True)
    if rate != sr:
        x = soxr.resample(x, rate, sr, quality="HQ")
    return x


def envelope(x, sr, ms=5.0):
    n = max(8, int(sr * ms / 1000))
    p = np.mean(x * x, axis=1)
    k = np.ones(n) / n
    return np.sqrt(np.maximum(fftconvolve(p, k, mode="same"), 1e-16))


def highpass(x, sr, hz):
    return sosfilt(butter(2, hz / (sr / 2), "high", output="sos"), x, axis=0).astype(np.float32)


def trim(x, sr, longest, tail_db=-56, head_db=-38, fade=0.18):
    env = envelope(x, sr)
    peak = env.max()
    over = np.flatnonzero(env > peak * 10 ** (head_db / 20))
    start = max(0, over[0] - int(0.0015 * sr))
    # A soft click before the real note (finger, breath) must not count as its beginning.
    x, env = x[start:], env[start:]
    loud = np.flatnonzero(env > peak * 10 ** (tail_db / 20))
    end = min(len(x), loud[-1] + int(0.03 * sr), int(longest * sr))
    x = x[:end].copy()
    f = min(int(fade * sr), len(x) // 3)
    x[-f:] *= (np.cos(np.linspace(0, np.pi, f)) * 0.5 + 0.5)[:, None].astype(np.float32)
    a = min(int(0.0008 * sr), len(x))
    x[:a] *= np.linspace(0, 1, a)[:, None].astype(np.float32)
    return x


def pitch(x, sr, lo=24, hi=104):
    """Fundamental (fractional MIDI note) by YIN over a few windows of the sustained part."""
    m = x.mean(axis=1)
    if sr > 24000:
        m = soxr.resample(m, sr, 16000); sr = 16000
    fmin, fmax = 440 * 2 ** ((lo - 69) / 12), 440 * 2 ** ((hi - 69) / 12)
    tmax, tmin = int(sr / fmin), max(2, int(sr / fmax))
    W = max(1600, 2 * tmax)
    res = []
    for at in (0.08, 0.16, 0.28, 0.45, 0.7):
        i = int(at * sr)
        if i + W + tmax >= len(m):
            break
        a = m[i:i + W + tmax]
        w = a[:W]
        corr = fftconvolve(a, w[::-1], mode="valid")[: tmax + 1]
        cs = np.concatenate([[0], np.cumsum(a * a)])
        e = cs[W:W + tmax + 1] - cs[: tmax + 1]
        d = np.maximum(e[0] + e - 2 * corr, 0)
        c = d * np.arange(len(d)) / np.maximum(np.cumsum(d), 1e-12)
        c[0] = 1
        seg = c[tmin:]
        under = np.flatnonzero(seg < max(0.12, seg.min() * 1.6 + 0.02))
        if len(under) == 0:
            continue
        t = under[0] + tmin
        while t + 1 < len(c) and c[t + 1] < c[t]:
            t += 1
        if 1 <= t < len(c) - 1:
            a0, b0, c0 = c[t - 1], c[t], c[t + 1]
            den = a0 - 2 * b0 + c0
            t = t + (0.5 * (a0 - c0) / den if abs(den) > 1e-12 else 0)
        res.append((69 + 12 * math.log2(sr / t / 440), c[int(round(t))]))
    if not res:
        return None, 1.0
    res.sort(key=lambda r: r[1])
    good = [r[0] for r in res[:3]]
    return float(np.median(good)), res[0][1]


def make_loop(x, sr, xfade):
    """Match the phase and level of two windows within a long, natural sustain."""
    # Some soft bow strokes are recorded as multi-second crescendos.
    # Preserve the last part of the bow entry, but ensure even a short
    # written note speaks before the next player comes in.
    onset = envelope(x, sr, 15)
    attack = np.flatnonzero(onset > onset.max() * 0.40)[0]
    allowance = int(sr * (0.18 if xfade > 0.5 else 0.11))
    if attack > allowance and len(x) - attack > int(0.35 * sr):
        x = x[attack - allowance:].copy()
        fade = allowance // 2
        x[:fade] *= (0.5 - 0.5 * np.cos(np.linspace(0, np.pi, fade)))[:, None]

    # Ease large swells without erasing the individual beats of the
    # vibrato. Do not amplify silence, breaths or the start of the bow.
    env = envelope(x, sr, 140)
    gain = np.clip((0.65 * env.max() / env) ** 0.45, 0.8, 1.35)
    ramp = np.clip(np.arange(len(x)) / (0.12 * sr), 0, 1)
    x = x * (1 + (gain - 1) * ramp)[:, None].astype(np.float32)
    env = envelope(x, sr, 140)
    peak = env.max()
    first = np.flatnonzero(env > peak * 0.55)[0] + int(0.10 * sr)
    last = min(np.flatnonzero(env > peak * 0.35)[-1], len(x) - int(0.055 * sr))
    span = last - first
    if span < int(0.15 * sr):
        return x, 0, 0

    # An ensemble needs a longer blend than a single reed or string.
    # Keep the bow, breath and vibrato intact instead of flattening the
    # whole recording to a constant RMS. Only join similar parts of it.
    xf = min(int(sr * min(0.32, xfade * 0.35)), span // 5)
    begin, stop = first + xf, first + span // 2
    zone = x[begin - xf:stop]
    energy = np.sum(zone * zone, axis=1)
    cs = np.concatenate(([0.0], np.cumsum(energy, dtype=np.float64)))
    start_power = np.maximum(cs[xf:] - cs[:-xf], 1e-14)
    starts = np.arange(begin, stop + 1)
    best = -np.inf
    for end in np.linspace(last, last - span // 6, 6, dtype=int):
        tail = x[end - xf:end]
        dot = fftconvolve(zone, tail[::-1], mode="valid", axes=0).sum(axis=1)
        end_power = max(np.sum(tail * tail), 1e-14)
        correlation = dot / np.sqrt(start_power * end_power)
        # Prefer a long loop when several matches are equally convincing.
        score = correlation - 0.24 * np.abs(np.log(start_power / end_power)) + 0.16 * (end - starts) / span
        k = np.argmax(score)
        if score[k] > best:
            best, ls, le, match = score[k], starts[k], end, correlation[k]

    # A raised cosine has zero slope at both ends. Correct for correlated
    # energy in the overlap, from equal power up to a coherent crossfade.
    b = 0.5 - 0.5 * np.cos(np.linspace(0, np.pi, xf))[:, None]
    a = 1 - b
    gain = 1 / np.sqrt(a * a + b * b + 2 * a * b * np.clip(match, 0, 1))
    seam = gain * (a * x[le - xf:le] + b * x[ls - xf:ls])
    # Let the codec see the real continuation past the wrap. A hard
    # cut to silence here can leak backwards through a Vorbis window.
    guard = x[ls:ls + int(0.025 * sr)].copy()
    guard[len(guard) // 2:] *= np.linspace(1, 0, len(guard) - len(guard) // 2)[:, None]
    return np.concatenate([x[:le - xf], seam, guard]).astype(np.float32), ls, le - ls


def refine_loops(path, zones, blocks, starts, sr):
    # The two copies of a waveform need not decode identically. Choose
    # a wrap point in the matched guard after encoding, keeping the period
    # and checking all four taps of the player's cubic interpolator.
    if not any(z.get("loop_len") for z in zones):
        return
    audio, _ = sf.read(path, dtype="float32", always_2d=True)
    for z in zones:
        if not z.get("loop_len"):
            continue
        block = z["block"]
        left = starts[block] + z["loop"]
        right = left + z["loop_len"]
        guard = starts[block] + len(blocks[block]) - right
        limit = min(int(0.010 * sr), guard // 2 - 3)
        if limit <= 0:
            continue
        a = audio[left - 2:left + limit + 2]
        b = audio[right - 2:right + limit + 2]
        error = np.sum((a - b) ** 2, axis=1)
        z["loop"] += int(np.argmin(np.convolve(error, [1, 4, 4, 1], mode="valid")))


def loudness(x, sr):
    y = highpass(x, sr, 60)
    env = envelope(y, sr, 80)
    return float(env.max())


def centroid(x, sr):
    m = x.mean(axis=1)[: int(0.4 * sr)]
    s = np.abs(np.fft.rfft(m * np.hanning(len(m))))
    f = np.fft.rfftfreq(len(m), 1 / sr)
    return float((s * f).sum() / max(s.sum(), 1e-9))


# ---------------------------------------------------------------- instruments

def write_mgi(path, sr, channels, zones, blocks, lead, q):
    """zones: dicts key_lo key_hi vel_lo vel_hi rr rr_n root gain start length loop loop_len"""
    gap = np.zeros((256, channels), np.float32)
    parts, at, starts = [], 256, []
    parts.append(gap)
    for b in blocks:
        starts.append(at)
        parts += [b, gap]
        at += len(b) + len(gap)
    audio = np.concatenate(parts)
    tmp = path.with_suffix(".ogg")
    with sf.SoundFile(tmp, "w", sr, channels, format="OGG", subtype="VORBIS", compression_level=1 - q) as f:
        for i in range(0, len(audio), 8192):
            f.write(audio[i:i + 8192])
    ogg = tmp.read_bytes()
    refine_loops(tmp, zones, blocks, starts, sr)
    tmp.unlink()
    out = struct.pack("<4sIIIIIf", b"MGI2", 2, sr, channels, len(audio), len(zones), lead)
    for z in zones:
        # Reserved field: normal stroke (0), release (1), mute (2), string resonance (3).
        out += struct.pack("<BBBBBBHffIIII", z["key_lo"], z["key_hi"], z["vel_lo"], z["vel_hi"], z["rr"], z["rr_n"], z.get("art", 0), z["root"], z["gain"], starts[z["block"]], len(blocks[z["block"]]), z.get("loop", 0), z.get("loop_len", 0))
    path.write_bytes(out + struct.pack("<I", len(ogg)) + ogg)
    return len(audio) / sr * channels


def store(x):
    """Peak-normalised copy and the gain that puts it back."""
    peak = float(np.abs(x).max())
    return (x * (0.89 / peak)).astype(np.float32), peak / 0.89


def align_piano_layers(zones, blocks, sr):
    # A quiet and a loud strike can start at opposite phases. Align the
    # fundamental before blending them. A fraction of a cycle is enough.
    previous = {}
    for z in zones:
        key, index = z["root"], z["block"]
        x = blocks[index]
        if key in previous:
            n = int(sr * 0.18)
            span = int(sr / (440 * 2 ** ((key - 69) / 12)) / 2)
            ref = previous[key][:n].mean(axis=1)
            cur = x[:n].mean(axis=1)
            scores = fftconvolve(cur, ref[::-1], mode="full")
            scores = scores[n - 1 - span:n + span]
            delta = int(np.argmax(scores)) - span
            if delta < 0:
                x = np.pad(x, ((-delta, 0), (0, 0)))
            if delta > 0:
                # Preserve the hammer transient even on low strings.
                delta = min(delta, int(sr * 0.0025))
                x = x[delta:]
                x[:32] *= np.linspace(0, 1, 32)[:, None]
                if scores[delta + span] < 0:
                    x = -x
            blocks[index] = x
        previous[key] = x


def piano_mechanics(cache, sr, zones, blocks):
    # Salamander records the key returning separately from the strings
    # settling against the damper. At the top the strings are undamped.
    names = tree(cache, "salamander")
    damper, resonance = {}, {}
    for path in names:
        m = re.fullmatch(rf"Samples/harmL{M.N}\.flac", path)
        if m:
            damper[note_number(m["note"])] = path
        m = re.fullmatch(rf"Samples/harmV3{M.N}\.flac", path)
        if m and 39 <= note_number(m["note"]) <= 87:
            resonance[note_number(m["note"])] = path
    paths = [(k, "Samples/rel%d.flac" % (k - 20)) for k in range(38, 95)]
    fetch_all(cache, [("salamander", p) for _, p in paths] +
              [("salamander", p) for p in (*damper.values(), *resonance.values())])
    # Keep the delay of the sympathetic vibration relative to the hammer.
    # Below the first partial these quiet recordings mostly contain rumble.
    for key, path in sorted(resonance.items()):
        hz = 440 * 2 ** ((key - 69) / 12)
        x = highpass(load(cache / "salamander" / path, True, sr), sr, 0.72 * hz)
        x = x[:int(sr * 1.45)]
        x[:int(sr * 0.01)] *= np.linspace(0, 1, int(sr * 0.01))[:, None]
        x[-int(sr * 0.18):] *= np.linspace(1, 0, int(sr * 0.18))[:, None]
        wave, gain = store(x)
        gain *= 0.010 / max(1e-8, loudness(x, sr))
        zones.append(dict(key_lo=key-1, key_hi=key+1, vel_lo=0, vel_hi=127, rr=0, rr_n=1,
                          root=key, gain=gain, block=len(blocks), art=3))
        blocks.append(wave)

    def sound(path, duration, level):
        x = highpass(load(cache / "salamander" / path, True, sr), sr, 55)
        x = trim(x, sr, duration, head_db=-35, fade=0.11)
        return x * (level / max(1e-8, loudness(x, sr)))
    tails = {k: sound(p, 0.68, 0.0062) for k, p in damper.items()}
    for key, path in paths:
        noise = sound(path, 0.36, 0.0026)
        root = min(tails, key=lambda k: abs(key - k))
        x = np.zeros((int(0.70 * sr), 2), dtype=np.float32)
        if key < 90 and abs(root - key) <= 2:
            tail = soxr.resample(tails[root], sr * 2 ** ((key - root) / 12), sr)
            n = min(len(x), len(tail))
            x[:n] += tail[:n] * min(1.0, (90 - key) / 8)
        offset = int(0.034 * sr)
        x[offset:offset + len(noise)] += noise
        wave, gain = store(x)
        zones.append(dict(key_lo=key, key_hi=key, vel_lo=0, vel_hi=127, rr=0, rr_n=1,
                          root=key, gain=gain, block=len(blocks), art=1))
        blocks.append(wave)


def accordion_releases(cache, sr, zones, blocks):
    # FreePats has separate takes when the button is released. Use the
    # preset's offsets and pitch corrections, including the borrowed C6.
    preset = next((cache / "accordion").rglob("*.sfz"))
    mapping = {}
    for path, key, tune, offset in re.findall(
            r"sample=(rel/[^\n]+?\.flac) pitch_keycenter=(\d+) .*?tune=(-?\d+)(?: offset=(\d+))?",
            preset.read_text()):
        mapping[int(key)] = (path, int(tune), int(offset or 0))
    for z in zones.copy():
        key = round(z["root"])
        path, tune, offset = mapping[key]
        x = highpass(load(preset.parent / path, False, sr), sr, 50)
        x = trim(x[offset:], sr, 0.4, fade=0.09)
        fade = min(len(x), int(0.03 * sr))
        x[:fade] *= np.linspace(0, 1, fade)[:, None]
        wave, gain = store(x)
        zones.append(dict(z, root=key - tune / 100, gain=0.005 * gain / loudness(x, sr),
                          loop=0, loop_len=0, block=len(blocks), art=1))
        blocks.append(wave)


def pitched(name, cache, out):
    o = M.PITCHED[name]
    sr = o.get("sr", 44100)
    items = []
    for part, (src, rx) in enumerate(o["take"]):
        rx = re.compile(rx)
        for p in tree(cache, src):
            m = rx.search(p)
            if m:
                g = m.groupdict()
                items.append(dict(src=src, path=p, part=part, note=g.get("note"), midi=g.get("midi"), vel=g.get("vel"), rr=int(g.get("rr") or 1), drum=g.get("drum")))
    if not items:
        raise RuntimeError(f"{name}: nothing matched")
    alias = o.get("alias", {})
    keep = []
    for it in items:
        if it["vel"] in alias:
            it["vel"] = alias[it["vel"]]
            if it["vel"] is None:
                continue
        keep.append(it)
    items = keep
    if isinstance(o.get("layers"), list):
        items = [i for i in items if i["vel"] in o["layers"]]
    if "keys" in o and not o.get("auto"):
        lo, hi = o["keys"]
        items = [i for i in items if lo <= (int(i["midi"]) if i["midi"] else note_number(i["note"])) <= hi]
    if o.get("dedup"):
        seen, u = set(), []
        for i in items:
            if (i["note"], i["part"]) not in seen:
                seen.add((i["note"], i["part"])); u.append(i)
        items = u
    files = fetch_all(cache, [(i["src"], i["path"]) for i in items]) if "archive" not in M.SOURCES[items[0]["src"]] else [cache / i["src"] / i["path"] for i in items]
    stereo = o.get("stereo", False)
    for it, f in zip(items, files):
        it["x"] = load(f, stereo, sr)
        named = int(it["midi"]) if it["midi"] else (note_number(it["note"]) if it["note"] else None)
        it["named"] = named
        x = trim(it["x"], sr, 6.0)
        it["f0"], it["conf"] = pitch(x, sr) if (o.get("auto") or named is None) else (None, 1)
    # The libraries number octaves differently; the measured pitch decides.
    if o.get("auto") and items[0]["named"] is not None:
        for part in {i["part"] for i in items}:
            sel = [i for i in items if i["part"] == part]
            off = [round((i["f0"] - i["named"]) / 12) for i in sel if i["f0"] and i["conf"] < 0.25]
            octv = int(np.median(off)) if off else 0
            for i in sel:
                i["root"] = i["named"] + 12 * octv
                if i["f0"] and i["conf"] < 0.3:
                    dev = (i["f0"] - i["root"] + 6) % 12 - 6
                    if abs(dev) < 0.6:
                        i["root"] += dev
    else:
        for i in items:
            i["root"] = i["f0"] if i["named"] is None else float(i["named"])
        items = [i for i in items if i["root"] is not None]
        if o.get("bydrum"):
            for d in {i["drum"] for i in items}:
                r = float(np.median([i["root"] for i in items if i["drum"] == d]))
                for i in items:
                    if i["drum"] == d:
                        i["root"] = r
    if "scale" in o:
        items = [i for i in items if o["scale"][0] - 2 <= i["root"] <= o["scale"][1] + 6]
        for i in items:
            i["key"] = round(i["root"])
        if o.get("thin"):
            keys = sorted({i["key"] for i in items})
            chosen, last = [], -99
            for k in keys:
                if k - last >= o["thin"]:
                    chosen.append(k); last = k
            u, seen = [], set()
            for i in items:
                if i["key"] in chosen and (i["key"], i["vel"]) not in seen:
                    seen.add((i["key"], i["vel"])); u.append(i)
            items = u
    for i in items:
        i["key"] = round(i["root"])
    if "keys" in o:
        items = [i for i in items if o["keys"][0] <= i["key"] <= o["keys"][1]]
    if "maxkey" in o:
        items = [i for i in items if i["key"] <= o["maxkey"]]
    # Velocity layers
    lay = o.get("layers")
    if isinstance(lay, str):
        n = int(lay.split(":")[1])
        by = {}
        for i in items:
            by.setdefault(i["key"], []).append(i)
        items = []
        for k, v in by.items():
            v.sort(key=lambda i: centroid(i["x"], sr))
            pick = [v[min(len(v) - 1, round(j * (len(v) - 1) / max(1, n - 1)))] for j in range(n)] if len(v) >= n else v
            for j, i in enumerate(pick):
                items.append(dict(i, layer=j if len(v) >= n else n - 1))
        vel = o["vel"]
    elif lay:
        for i in items:
            i["layer"] = lay.index(i["vel"])
        vel = o["vel"]
    else:
        for i in items:
            i["layer"] = 0
        vel = [127]
    # Sound of every sample
    lo_len, hi_len = o["len"]
    blocks, leads = [], []
    for i in items:
        t = np.clip((i["key"] - 36) / 60, 0, 1)
        x = trim(highpass(i["x"], sr, 24), sr, lo_len + (hi_len - lo_len) * t, fade=0.25 if not o.get("loop") else 0.02)
        i["loop"] = i["loop_len"] = 0
        if o.get("loop"):
            x, i["loop"], i["loop_len"] = make_loop(x, sr, o["loop"])
        env = envelope(x, sr, 10)
        leads.append(np.flatnonzero(env > env.max() * 0.4)[0] / sr)
        level = loudness(x, sr)
        x, g = store(x)
        i["gain"] = 0.16 / level * g
        i["block"] = len(blocks)
        blocks.append(x)
        del i["x"]
    # Keyboard: each layer and part spreads its roots over its range
    zones = []
    splits = o.get("split") or [(0, 127)] * (max(i["part"] for i in items) + 1)
    layers = sorted({i["layer"] for i in items})
    for part in sorted({i["part"] for i in items}):
        lo_k, hi_k = splits[part] if o.get("split") else (0, 127)
        if not o.get("split") and part > 0:
            continue
        pool = [i for i in items if (i["part"] == part or not o.get("split"))]
        prev = 0
        for L in range(len(vel)):
            sel = [i for i in pool if i["layer"] == L] or [i for i in pool if i["layer"] == min(layers, key=lambda q: abs(q - L))]
            if o.get("sparse"):
                # Not every note was recorded at every dynamic: borrow the nearest layer.
                have = {i["key"] for i in sel}
                for i in sorted(pool, key=lambda item: abs(item["layer"] - L)):
                    if min((abs(i["key"] - h) for h in have), default=99) >= 5:
                        sel.append(i); have.add(i["key"])
            keys = sorted({i["key"] for i in sel if lo_k - 7 <= i["key"] <= hi_k + 7}) or sorted({i["key"] for i in sel})
            for n, k in enumerate(keys):
                a = lo_k if n == 0 else (keys[n - 1] + k) // 2 + 1
                b = hi_k if n == len(keys) - 1 else (k + keys[n + 1]) // 2
                if b < lo_k or a > hi_k:
                    continue
                same = [i for i in sel if i["key"] == k]
                for r, i in enumerate(same):
                    zones.append(dict(key_lo=max(a, lo_k), key_hi=min(b, hi_k), vel_lo=prev, vel_hi=vel[L], rr=r, rr_n=len(same), root=i["root"], gain=i["gain"], block=i["block"], loop=i["loop"], loop_len=i["loop_len"]))
            prev = vel[L] + 1
    used = sorted({z["block"] for z in zones})
    remap = {b: n for n, b in enumerate(used)}
    for z in zones:
        z["block"] = remap[z["block"]]
    blocks = [blocks[b] for b in used]
    if name in ("bass_finger", "bass_upright", "gtr_di", "gtr_jazz", "gtr_steel", "gtr_nylon"):
        from plucked import finish_strings
        finish_strings(name, o, cache, sr, zones, blocks, leads)
    if o.get("releases"):
        align_piano_layers(zones, blocks, sr)
        piano_mechanics(cache, sr, zones, blocks)
    if name == "accordion":
        accordion_releases(cache, sr, zones, blocks)
    dur = write_mgi(out / f"{name}.mgi", sr, 2 if stereo else 1, zones, blocks, float(np.median(leads)), o.get("q", 0.4))
    roots = sorted({z["root"] for z in zones})
    return f"{name:14s} {len(blocks):4d} samples {len(zones):4d} zones {dur:6.0f} s  {(out / f'{name}.mgi').stat().st_size / 1e6:5.2f} MB  roots {roots[0]:.1f}–{roots[-1]:.1f}  lead {np.median(leads) * 1000:.0f} ms  loops {sum(1 for z in zones if z.get('loop_len'))}"


def kit(name, cache, out):
    o = M.KITS[name]
    sr, stereo = 44100, o["stereo"]
    zones, blocks = [], []

    def add(voice, layers, tune=0):
        """layers: list of lists of arrays, soft to loud"""
        key = M.K[voice]
        n = len(layers)
        for L, takes in enumerate(layers):
            lo, hi = (0 if L == 0 else int(round(127 * (L / n) ** 0.85)) + 1), (127 if L == n - 1 else int(round(127 * ((L + 1) / n) ** 0.85)))
            levels = [max(float(np.abs(x).max()) * 0.55, float(envelope(x, sr, 20).max())) for x in takes]
            gains = np.full(len(takes), 0.35)
            if "parts" in o:
                # The voice already applies a 26 dB velocity curve. Retain
                # some of each take's dynamics without a jump between layers.
                gains *= np.clip((np.array(levels) / np.median(levels)) ** 0.35, 0.9, 1.1)
                gains *= 0.87 + 0.18 * L / max(n - 1, 1)
            for r, (x, level, gain) in enumerate(zip(takes, levels, gains)):
                x, g = store(x)
                # The open tabla strokes resonate near D#4 (315 Hz) and
                # C#5 (557 Hz). Set the root per take before compression.
                low, high, root = key, key, float(key - tune)
                if voice in ("tun", "na"):
                    low = 94 if voice == "tun" else 106
                    high = low + 11
                    centre = 315 if voice == "tun" else 557
                    target = 440 * 2 ** (((63 if voice == "tun" else 73) - 69) / 12)
                    y = x[int(.06*sr):int(.38*sr), 0]
                    spectrum = abs(np.fft.rfft(y*np.hanning(len(y)), n=sr))
                    hz = centre - 18 + np.argmax(spectrum[centre-18:centre+19])
                    root += 12 * math.log2(hz / target)
                zones.append(dict(key_lo=low, key_hi=high, vel_lo=lo, vel_hi=hi, rr=r, rr_n=len(takes), root=root, gain=gain / level * g, block=len(blocks)))
                blocks.append(x)

    if "parts" in o:
        jobs, plan = [], []
        for p in o["parts"]:
            have = set(tree(cache, p["source"]))
            layers = []
            for vals in p["layers"]:
                takes = []
                if p["rr"]:
                    combos = [(v, r) for v in vals for r in range(1, p["n"] + 1)]
                else:
                    combos = [(v, None) for v in vals[: p["n"]]]
                for v, r in combos:
                    files = []
                    for mic, g in p["mics"].items():
                        path = p["path"].format(mic=mic, v=v, r=r, rr=f"_rr{r}" if r else "")
                        if path not in have:
                            raise ValueError(f"{name}: missing drum microphone {path}")
                        delay = round(sr * p.get("delay_ms", {}).get(mic, 0) / 1000)
                        files.append((path, g, delay))
                    if files:
                        takes.append(files); jobs += [(p["source"], f[0]) for f in files]
                if takes:
                    layers.append(takes)
            if not layers:
                print("  !", name, p["voice"], "nothing found", p["path"], file=sys.stderr)
                continue
            plan.append((p, layers))
        fetch_all(cache, sorted(set(jobs)))
        for p, layers in plan:
            done = []
            for takes in layers:
                xs = []
                for files in takes:
                    mix = None
                    for path, g, delay in files:
                        x = load(cache / p["source"] / path, stereo, sr) * g
                        if delay:
                            x = np.pad(x, ((delay, 0), (0, 0)))
                        if mix is None:
                            mix = x
                        else:
                            n = max(len(mix), len(x))
                            mix = np.pad(mix, ((0, n - len(mix)), (0, 0))) + np.pad(x, ((0, n - len(x)), (0, 0)))
                    # Several close mics already start on the stick. Give
                    # the trim fade-in a short lead-in to keep that transient.
                    mix = np.pad(mix, ((round(0.00065 * sr), 0), (0, 0)))
                    fade = min(0.7, p["len"] * 0.25)
                    # Cue a foot chick on contact, after the pedal noise.
                    head = -15 if p["voice"] == "pedal" else -30
                    x = trim(highpass(mix, sr, 28), sr, p["len"], tail_db=-60, head_db=head, fade=fade)
                    x = studio.shape(name, p["voice"], x, sr, len(done) * 16 + len(xs))
                    if p["voice"] == "stir":
                        # The source is a continuous circular sweep. Ease
                        # into the next stroke as the previous one fades.
                        rise = min(len(x), round(0.055 * sr))
                        x[:rise] *= np.sin(np.linspace(0, np.pi / 2, rise))[:, None]
                    xs.append(x)
                done.append(xs)
            add(p["voice"], done, p.get("tune", 0))
    else:
        for voice, src, rx, length in o["files"]:
            r = re.compile(rx)
            hits = {}
            for path in tree(cache, src):
                m = r.search(path)
                if m and path.lower().endswith((".wav", ".flac")):
                    hits.setdefault((m.groupdict().get("vel") or "1").strip("_"), []).append(path)
            if not hits:
                print("  !", name, voice, "nothing found", rx, file=sys.stderr)
                continue
            order = ["pp", "p", "mp", "mp1", "mf", "mf1", "f", "f1", "ff", "fff", "fff1"]
            vels = sorted(hits, key=lambda v: order.index(v) if v in order else int(v))
            fetch_all(cache, [(src, p) for v in vels for p in hits[v][:3]])
            add(voice, [[trim(highpass(load(cache / src / p, stereo, sr), sr, 28), sr, length, tail_db=-60, head_db=-30 if voice != "cym_roll" else -50, fade=min(0.35, length * 0.4)) for p in hits[v][:3]] for v in vels])
    dur = write_mgi(out / f"{name}.mgi", sr, 2 if stereo else 1, zones, blocks, 0.0, o.get("q", 0.42))
    return f"{name:14s} {len(blocks):4d} samples {len(zones):4d} zones {dur:6.0f} s  {(out / f'{name}.mgi').stat().st_size / 1e6:5.2f} MB  voices {len({z['key_lo'] for z in zones})}"


def one(args):
    name, cache, out = args
    try:
        if name in world.STRINGS:
            return world.render(name, out, store, loudness, write_mgi)
        return (kit if name in M.KITS else pitched)(name, cache, out)
    except Exception as e:
        import traceback
        return f"{name:14s} FAILED {e}\n" + traceback.format_exc()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cache", type=Path, required=True)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("names", nargs="*")
    a = ap.parse_args()
    a.cache.mkdir(parents=True, exist_ok=True)
    a.out.mkdir(parents=True, exist_ok=True)
    names = a.names or list(M.PITCHED) + list(M.KITS) + list(world.STRINGS)
    # Resolve each shared tree once before workers start. Modelled strings
    # need no downloads, even on a machine without a populated cache.
    sources = set()
    for name in names:
        sources.update(src for src, _ in M.PITCHED.get(name, {}).get("take", []))
        kit = M.KITS.get(name, {})
        sources.update(part["source"] for part in kit.get("parts", []))
        sources.update(source for _, source, _, _ in kit.get("files", []))
    for source in sorted(sources):
        tree(a.cache, source)
    with ProcessPoolExecutor(6) as ex:
        failed = 0
        for line in ex.map(one, [(n, a.cache, a.out) for n in names]):
            print(line, flush=True)
            failed += "FAILED" in line
    total = sum(f.stat().st_size for f in a.out.glob("*.mgi"))
    print(f"bank: {total / 1e6:.1f} MB in {len(list(a.out.glob('*.mgi')))} instruments")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()

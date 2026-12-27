#!/usr/bin/env python3
"""Builds the instrument bank of the app from openly licensed recordings.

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

NOTE = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}
UA = {"User-Agent": "sample-bank-builder"}


def note_number(text):
    m = re.fullmatch(r"([A-Ga-g])(#|b|s)?(-?\d)", text)
    return NOTE[m[1].lower()] + {"#": 1, "s": 1, "b": -1, None: 0}[m[2]] + 12 * (int(m[3]) + 1)


# ---------------------------------------------------------------- downloading

def tree(cache, name):
    src = M.SOURCES[name]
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
    url = f"https://raw.githubusercontent.com/{M.SOURCES[name]['repo']}/HEAD/{urllib.parse.quote(path)}"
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
    """Finds two similar places in the held part and bakes a crossfade, so the note can last for ever."""
    env = envelope(x, sr, 60)
    peak = env.max()
    held = np.flatnonzero(env > peak * 0.30)
    end = min(held[-1], len(x) - int(0.02 * sr))
    first = np.flatnonzero(env > peak * 0.7)[0]
    xf = int(xfade * sr)
    begin = max(int(first + 0.10 * sr), xf + 8)
    if end - begin < 2 * xf + int(0.15 * sr):
        xf = max(int(0.03 * sr), (end - begin) // 4)
        begin = max(int(first + 0.06 * sr), xf + 8)
    if end - begin < int(0.12 * sr):
        return x, 0, 0
    # Level the held part, so that the loop neither swells nor sinks.
    ref = np.median(env[begin:end])
    g = np.clip(ref / np.maximum(env, 1e-9), 0.5, 2.2)
    ramp = np.clip((np.arange(len(x)) - (begin - xf)) / max(1, xf), 0, 1)
    x = x * (1 + (g - 1) * ramp)[:, None].astype(np.float32)
    m = x.mean(axis=1)
    w = min(int(0.05 * sr), xf) if xfade < 0.5 else xf // 2
    tgt = m[end - w:end]
    hi = begin + int((end - begin) * 0.55)
    zone = m[begin - w:hi]
    c = fftconvolve(zone, tgt[::-1], mode="valid")
    cs = np.concatenate([[0], np.cumsum(zone * zone)])
    nrm = np.sqrt(np.maximum(cs[w:] - cs[:-w], 1e-12) * np.sum(tgt * tgt) + 1e-12)
    c = c / nrm[: len(c)]
    best = int(np.argmax(c))
    ls, le = begin + best, end
    t = np.linspace(0, 1, xf)[:, None].astype(np.float32)
    if c[best] > 0.85:
        a, b = 1 - t, t
    else:
        a, b = np.sqrt(1 - t), np.sqrt(t)
    x[le - xf:le] = x[le - xf:le] * a + x[ls - xf:ls] * b
    guard = 16
    out = np.concatenate([x[:le], x[ls:ls + guard]])
    return out.astype(np.float32), ls, le - ls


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
    tmp.unlink()
    out = struct.pack("<4sIIIIIf", b"MGI2", 2, sr, channels, len(audio), len(zones), lead)
    for z in zones:
        out += struct.pack("<BBBBBBHffIIII", z["key_lo"], z["key_hi"], z["vel_lo"], z["vel_hi"], z["rr"], z["rr_n"], 0, z["root"], z["gain"], starts[z["block"]], len(blocks[z["block"]]), z.get("loop", 0), z.get("loop_len", 0))
    path.write_bytes(out + struct.pack("<I", len(ogg)) + ogg)
    return len(audio) / sr * channels


def store(x):
    """Peak-normalised copy and the gain that puts it back."""
    peak = float(np.abs(x).max())
    return (x * (0.89 / peak)).astype(np.float32), peak / 0.89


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
                for i in pool:
                    if min((abs(i["key"] - h) for h in have), default=99) >= 5 and abs(i["layer"] - L) == 1:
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
    dur = write_mgi(out / f"{name}.mgi", sr, 2 if stereo else 1, zones, blocks, float(np.median(leads)), o.get("q", 0.4))
    roots = sorted({z["root"] for z in zones})
    return f"{name:14s} {len(blocks):4d} samples {len(zones):4d} zones {dur:6.0f} s  {(out / f'{name}.mgi').stat().st_size / 1e6:5.2f} MB  roots {roots[0]:.1f}–{roots[-1]:.1f}  lead {np.median(leads) * 1000:.0f} ms  loops {sum(1 for z in zones if z.get('loop_len'))}"


def kit(name, cache, out):
    o = M.KITS[name]
    sr, stereo = 44100, o["stereo"]
    zones, blocks = [], []

    def add(voice, layers):
        """layers: list of lists of arrays, soft to loud"""
        key = M.K[voice]
        n = len(layers)
        for L, takes in enumerate(layers):
            lo, hi = (0 if L == 0 else int(round(127 * (L / n) ** 0.85)) + 1), (127 if L == n - 1 else int(round(127 * ((L + 1) / n) ** 0.85)))
            for r, x in enumerate(takes):
                level = max(float(np.abs(x).max()) * 0.55, float(envelope(x, sr, 20).max()))
                x, g = store(x)
                zones.append(dict(key_lo=key, key_hi=key, vel_lo=lo, vel_hi=hi, rr=r, rr_n=len(takes), root=float(key), gain=0.35 / level * g, block=len(blocks)))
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
                        if path in have:
                            files.append((path, g))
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
                    for path, g in files:
                        x = load(cache / p["source"] / path, stereo, sr) * g
                        if mix is None:
                            mix = x
                        else:
                            n = max(len(mix), len(x))
                            mix = np.pad(mix, ((0, n - len(mix)), (0, 0))) + np.pad(x, ((0, n - len(x)), (0, 0)))
                    xs.append(trim(highpass(mix, sr, 28), sr, p["len"], tail_db=-60, head_db=-30, fade=min(0.3, p["len"] * 0.35)))
                done.append(xs)
            add(p["voice"], done)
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
    for s in M.SOURCES:
        tree(a.cache, s)
    names = a.names or list(M.PITCHED) + list(M.KITS)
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

"""Additional recorded articulations from the same pickup/microphone as the played string."""
import math
import re

import numpy as np
from scipy.signal import butter, sosfilt

from build_bank import centroid, envelope, fetch_all, highpass, load, loudness, note_number, store, tree, trim


def string_noises(options, cache, sr, zones, blocks):
    source = options["take"][0][0]
    roots = {round(z["root"]) for z in zones}
    release, offset = options["release"]
    patterns = [(1, re.compile(release))]
    if options.get("mute"):
        patterns.append((2, re.compile(options["mute"])))
    # Shinyguitar numbers strings from low to high. Dead notes have no
    # stable fundamental, so follow the register of the hand on each string.
    muted = (42, 47, 52, 57, 62, 69)
    for art, regex in patterns:
        groups = {}
        for path in sorted(tree(cache, source)):
            m = regex.fullmatch(path)
            if not m:
                continue
            if art == 1:
                key = note_number(m["note"]) + offset
                if key not in roots:
                    continue
            else:
                key = muted[int(m["string"]) - 1]
            groups.setdefault(key, []).append(path)
        keys = sorted(groups)
        if not keys or (art == 2 and len(keys) != 6):
            raise ValueError(f"{source}: incomplete articulation {art}")
        files = iter(fetch_all(cache, [(source, p) for k in keys for p in groups[k]]))
        for i, key in enumerate(keys):
            lo = 0 if not i else (keys[i - 1] + key) // 2 + 1
            hi = 127 if i + 1 == len(keys) else (key + keys[i + 1]) // 2
            for rr in range(len(groups[key])):
                x = highpass(load(next(files), False, sr), sr, 46)
                x = trim(x, sr, 0.32 if art == 1 else 0.38, fade=0.052)
                # A peak guard keeps a single finger click from dominating a chord.
                level = max(float(envelope(x, sr, 32).max()), float(np.abs(x).max()) * 0.22)
                x, gain = store(x)
                target = 0.16 * 10 ** (-29 / 20) if art == 1 else 0.16
                zones.append(dict(key_lo=lo, key_hi=hi, vel_lo=0, vel_hi=127, art=art,
                                  rr=rr, rr_n=len(groups[key]), root=float(key),
                                  gain=gain * target / level, block=len(blocks)))
                blocks.append(x)


def nylon_takes(sr, zones, blocks, leads):
    # Keep finger contact, trim long stretches of low-level handling noise
    # preceding the attack. Recompute the start offset used by the player.
    leads.clear()
    for i, x in enumerate(blocks):
        env = envelope(x, sr, 5)
        start = np.flatnonzero(env > 0.3 * env.max())[0]
        offset = max(0, start - int(sr * 0.015))
        if offset:
            x = x[offset:].copy()
            ramp = int(sr * 0.002)
            x[:ramp] *= np.linspace(0, 1, ramp)[:, None]
            blocks[i] = x
        env = envelope(x, sr, 10)
        leads.append(np.flatnonzero(env > env.max() * 0.4)[0] / sr)

    # FreePats has one take per fret. For repeats, borrow a neighbouring
    # recording no more than one semitone away, preferring similar timbre.
    original = list(zones)
    colour = [math.log(centroid(x, sr)) for x in blocks]
    zones.clear()
    for z in original:
        key = round(z["root"])
        choices = [p for p in original if abs(round(p["root"]) - key) == 1]
        if not choices or z["rr_n"] != 1 or z["key_lo"] != z["key_hi"]:
            zones.append(z)
            continue
        def distance(p):
            return abs(colour[z["block"]] - colour[p["block"]])
        alt = min(choices, key=distance)
        if distance(alt) > 0.4:
            zones.append(z)
            continue
        zones.append(dict(z, rr_n=2))
        zones.append(dict(z, rr=1, rr_n=2, block=alt["block"], root=alt["root"], gain=alt["gain"]))


def finish_strings(name, options, cache, sr, zones, blocks, leads):
    if name == "gtr_nylon":
        nylon_takes(sr, zones, blocks, leads)
    if name in ("bass_finger", "bass_upright"):
        # The DI has both pickups wide open. Roll the tone control back for
        # gentle attacks, keeping the string buzz on the strongest notes.
        tone = butter(1, 350 / (sr / 2), "low", output="sos")
        for z in zones:
            i = z["block"]
            x = blocks[i]
            if name == "bass_finger":
                amount = 0.73 if z["vel_hi"] <= 95 else 0.55 if z["vel_hi"] < 127 else 0.33
                x = x + amount * (sosfilt(tone, x, axis=0) - x)
            else:
                # The room rumbles near 60 Hz. Keep the low string's
                # fundamental intact and filter more on higher frets.
                fundamental = 440 * 2 ** ((z["root"] - 69) / 12)
                if fundamental < 80:
                    continue
                x = highpass(x, sr, fundamental * 0.57)
            level = loudness(x, sr)
            blocks[i], gain = store(x)
            z["gain"] = gain * 0.16 / level
    if "release" in options:
        string_noises(options, cache, sr, zones, blocks)

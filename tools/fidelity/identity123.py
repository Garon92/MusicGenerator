"""Descriptive paired solo diagnostics at the output of Composer::next.

From the repository root, using two archives with the same compose.h ABI:
nice -n 16 python3 -B tools/fidelity/identity123.py BASE.a TRIAL.a OUTPUT

Each song carries equal weight. Percentages have no universal direction of
improvement. The gates include performance offsets and held notes from a
previous bar, without audio envelopes or effects. Missing denominators stay
blank. Verse is section a, peak is b/d excluding an introductory hook.
Verse comp clear is the fraction of primary accompaniment time free of lead,
counter, pad and arp. Long pad means notes held for at least two beats.
Lead matches are unisons or octaves in other pitched parts except bass
within 60 ms of lead onset. Runs require the same part and interval on
three or more consecutive attacks within the bar. These include coincident
chord tones. Signatures are the fractions of verse and peak bars showing
a named behavior, with definitions in identity123.cpp. Instrument counts
are based on notes actually triggered, including kit family for percussion.
A song can contribute several instruments per role.
"""

import argparse
import csv
import os
import statistics
import subprocess
import tempfile
from collections import Counter
from pathlib import Path

STYLES = """dancehall reggaeton dub reggae poprap gangsterrap rap modernhiphop
numetal alternativerock rock metalcore chiptune salsa cumbia gospel soul swing flamenco""".split()
METRICS = """verse_lead peak_lead peak_minus_verse pad long_pad lead_with_pad
verse_comp_clear lead_c5_up lead_matches lead_runs signature_bars""".split()


def read(path, first, count):
    expected = [(s, 975731 + 7919 * i) for s in STYLES for i in range(first, first + count)]
    with path.open() as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    if expected != [(r["style"], int(r["seed"])) for r in rows]:
        raise ValueError(f"{path}: incomplete or reordered comparison")
    by_style = {s: [] for s in STYLES}
    for r in rows:
        by_style[r["style"]].append(r)
        r["peak_minus_verse"] = ""
        if r["peak_lead"] and r["verse_lead"]:
            r["peak_minus_verse"] = str(float(r["peak_lead"]) - float(r["verse_lead"]))
        for metric in METRICS:
            if metric != "peak_minus_verse" and r[metric] and not 0 <= float(r[metric]) <= 100:
                raise ValueError((path, r["style"], r["seed"], metric, r[metric]))
    return by_style


def usage(rows):
    songs, notes = Counter(), Counter()
    for r in rows:
        for item in r["instruments"].split():
            role, patch, n = item.split(":")
            songs[role, patch] += 1
            notes[role, patch] += int(n)
    return songs, notes


def summary(out, base, trial):
    with (out / "paired.tsv").open("w") as a, (out / "instruments.tsv").open("w") as b:
        metrics = csv.writer(a, delimiter="\t", lineterminator="\n")
        patches = csv.writer(b, delimiter="\t", lineterminator="\n")
        metrics.writerow("style metric pairs base_pct trial_pct delta_pp median_delta_pp lower equal higher".split())
        patches.writerow("style role patch songs base_songs trial_songs base_notes trial_notes".split())
        for style in STYLES:
            old, new = base[style], trial[style]
            for x, y in zip(old, new):
                for key in ("seed", "bars", "verse_bars", "peak_bars", "signature"):
                    if x[key] != y[key]:
                        raise ValueError((style, x["seed"], key, x[key], y[key]))
            for m in METRICS:
                pairs = [(float(x[m]), float(y[m])) for x, y in zip(old, new) if x[m] and y[m]]
                label = m if m != "signature_bars" else "bars_" + next(
                    (r["signature"] for r in old if r["signature"]), "none")
                if not pairs:
                    metrics.writerow([style, label, 0, "", "", "", "", 0, 0, 0])
                    continue
                x, y = zip(*pairs)
                d = [round(v - u, 6) for u, v in pairs]
                stats = [statistics.mean(x), statistics.mean(y), statistics.mean(d), statistics.median(d)]
                metrics.writerow([style, label, len(pairs), *(f"{v:.4f}" for v in stats),
                                  sum(v < 0 for v in d), d.count(0), sum(v > 0 for v in d)])
            old_songs, old_notes = usage(old)
            new_songs, new_notes = usage(new)
            for key in sorted(old_songs.keys() | new_songs.keys()):
                patches.writerow([style, *key, len(old), old_songs[key], new_songs[key],
                                  old_notes[key], new_notes[key]])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path)
    parser.add_argument("trial", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--first", type=int, default=23101)
    parser.add_argument("--count", type=int, default=128)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    compiler = os.environ.get("CXX", "c++")
    versions = []
    with tempfile.TemporaryDirectory(dir=args.out) as temp:
        probe = Path(temp) / "probe"
        obj = probe.with_suffix(".o")
        subprocess.run([compiler, "-std=c++20", "-O3", "-Wall", "-Wextra", "-Iengine/src",
                        "-c", Path(__file__).with_suffix(".cpp"), "-o", obj], check=True)
        for tag, archive in (("base", args.base), ("trial", args.trial)):
            subprocess.run([compiler, "-pthread", obj, archive, "-o", probe], check=True)
            path = args.out / (tag + ".tsv")
            with path.open("w") as f:
                subprocess.run([probe, str(args.first), str(args.count), *STYLES], stdout=f, check=True)
            versions.append(read(path, args.first, args.count))
            print(f"{tag}: {len(STYLES)} x {args.count} complete songs", flush=True)
    summary(args.out, *versions)


if __name__ == "__main__":
    main()

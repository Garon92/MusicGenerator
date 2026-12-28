"""Paired, descriptive score audit. No reward, grade, or classifier accuracy."""
import argparse
import csv
import math
from collections import Counter
from itertools import groupby
from pathlib import Path
from statistics import mean, stdev


# Only flag a proposed timbre when it is specific enough to test the
# instrumental arrangement in traits.tsv. This is not a genre definition.
MARKERS = {
    "bass_reese|bass_neuro": "dnb jungle",
    "bass_wobble|bass_neuro": "dubstep",
    "bass_roll": "psytrance",
    "bass_808": "trap drill phonk traplatino",
    "lead_chip|arp_square|chip_arp": "chiptune",
    "rhodes|rhodes_dark|wurli": "neosoul smoothjazz acidjazz citypop jazzrap",
    "gtr_funk|gtr_clean": "funk disco nudisco afrobeat highlife newwave ska",
    "organ|organ_soft|pipeorgan": "gospel soul",
    "bass_upright|contrabass": "swing jazz bebop",
    "clarinet": "dixieland",
    "trumpet|brass|sax_tenor|sax_alto": "electroswing bigband banda",
    "gtr_dist|gtr_heavy|gtr_crunch":
        "rock hardrock grunge punk poppunk metal alternativemetal metalcore numetal deathmetal blackmetal",
    "strings|strings_spic|horns|violin": "orchestra symphonicmetal film",
    "gtr_steel|gtr_nylon": "folk indiefolk folkrock country acousticpop",
    "gtr_nylon": "classicalguitar bossa flamenco",
    "gtr_nylon|gtr_steel|gtr_clean": "bachata",
    "banjo": "bluegrass",
    "violin|flute": "celtic irishfolk",
    "accordion": "norteno sertanejo",
    "violin|trumpet": "mariachi",
    "cavaquinho": "pagode",
    "harpsi": "baroque",
    "piano|piano_soft|piano_bright": "ragtime piano mandopop popballad",
    "tanpura": "hindustaniclassical",
    "flute": "dangdut",
    "guitarra_pt": "fado",
}

# The anchors are deliberately not interchangeable. The two-step cell is
# only one option in drum and bass. Half time and double time may alternate.
ANCHORS = {
    "dnb": "dnb", "liquidfunk": "dnb", "reggaeton": "dembow", "numetal": "lock",
    "dubstep": "half", "soca": "offbass", "fusion": "offbass",
    **{style: "percs" for style in "salsa latinrock merengue samba cumbia bachata latinjazz".split()},
}


def groups(path):
    with open(path, newline="", encoding="utf-8") as file:
        for style, rows in groupby(csv.DictReader(file, delimiter="\t"), key=lambda r: r["style"]):
            batch = {}
            for row in rows:
                seed = int(row["seed"])
                if seed in batch or not row["patches"]:
                    raise ValueError(f"{style} bad row for seed {seed}")
                batch[seed] = row
            yield style, batch


def fraction(row, numerator, denominator):
    n = float(row[denominator])
    if not n:
        return None
    if numerator == "noKit":
        return 100 * (1 - int(row["kits"]) / n)
    return 100 * float(row[numerator]) / n


def lift(row, key):
    a, b = int(row["a"]), int(row["peak"])
    if not a or not b:
        return None
    return float(row["peak" + key]) / b - float(row["a" + key]) / a


def marker(style):
    return next((names for names, styles in MARKERS.items() if style in styles.split()), "")


def prevalence(rows, field):
    counts = Counter(name for row in rows for name in row[field].split(","))
    return ",".join(f"{key}={counts[key]}" for key in sorted(counts, key=lambda x: (-counts[x], x)))


def analyze(style, profile, pairs, log):
    rule = profile["groove"]
    anchor = ANCHORS.get(style, {"floor": "floor", "backbeat": "back", "broken": "broken",
                                "none": "noKit"}.get(rule, ""))
    row = dict(style=style, name=profile["name"], songs=len(pairs), anchor=anchor, marker=marker(style))

    def paired(name, compute, count=None):
        results = [(compute(a), compute(b)) for a, b in pairs]
        values = [(a, b) for a, b in results if a is not None and b is not None]
        if count:
            row[count] = len(values)
        row[name + "_121"] = round(mean(a for a, b in values), 3) if values else ""
        row[name + "_122"] = round(mean(b for a, b in values), 3) if values else ""
        if values:
            changes = [b-a for a, b in values]
            se = stdev(changes)/math.sqrt(len(changes)) if len(changes)>1 else ""
            log.append((style, name, len(values), mean(changes), se))

    denom = "body" if anchor in {"noKit", "percs"} else "four"
    paired("anchorPct", lambda r: fraction(r, anchor, denom) if anchor else None, "anchorN")
    for field in ("floor", "back", "half", "broken", "lock", "offbass"):
        paired(field + "Pct", lambda r: fraction(r, field, "four"), "fourN" if field=="floor" else None)
    for field in ("lead", "bass", "kits", "percs"):
        paired(field + "Pct", lambda r: fraction(r, field, "body"), "bodyN" if field=="lead" else None)
    paired("unisonPct", lambda r: fraction(r, "unison", "notes"), "melodyN")
    paired("semitonePct", lambda r: fraction(r, "semitone", "notes"))
    paired("outsidePct", lambda r: fraction(r, "out", "strong"), "strongN")
    paired("returnPct", lambda r: fraction(r, "echo", "eligible"), "returnN")
    paired("variedPct", lambda r: fraction(r, "change", "eligible"))
    paired("riffPct", lambda r: fraction(r, "figureEcho", "figureN"), "riffN")
    paired("riffVariedPct", lambda r: fraction(r, "figureChange", "figureN"))
    paired("partLift", lambda r: lift(r, "Parts"), "formN")
    paired("attackLift", lambda r: lift(r, "Weight"))
    for version, tracks in zip(("_121", "_122"), zip(*pairs)):
        first = [r["firstPhrase"] for r in tracks if r["firstPhrase"]!="0"]
        row["phrasesN" + version] = len(first)
        row["distinct" + version] = len(set(first))
        row["forms" + version] = len({r["form"] for r in tracks})
        patches = [set(r["patches"].split(",")) for r in tracks]
        tokens = set(row["marker"].split("|"))
        row["markerSongs" + version] = sum(bool(tokens & p) for p in patches) if row["marker"] else ""
        row["flute" + version] = sum("flute" in p for p in patches)
        row["whistle" + version] = sum("lead_whistle" in p for p in patches)
        row["families" + version] = prevalence(tracks, "families")
        row["leadPatches" + version] = prevalence(tracks, "solo")
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--changes", type=Path)
    args = parser.parse_args()
    with Path(__file__).with_name("traits.tsv").open(encoding="utf-8") as f:
        profiles = {r["style"]: r for r in csv.DictReader(f, delimiter="\t")}
    seeds = {73070011 + 10007*i for i in range(100)}
    rows, changes = [], []
    for (name, a), (other, b) in zip(groups(args.baseline), groups(args.candidate), strict=True):
        if name!=other or a.keys()!=seeds or b.keys()!=seeds:
            raise ValueError(f"{name}/{other}: expected matched styles and 100 distinct seeds")
        pairs = [(a[i], b[i]) for i in sorted(seeds)]
        rows.append(analyze(name, profiles[name], pairs, changes))
    if len(rows)!=150 or {row["style"] for row in rows}!=profiles.keys():
        raise ValueError("Missing or repeated styles")
    with args.output.open("w", encoding="utf-8", newline="") as out:
        writer = csv.DictWriter(out, fieldnames=rows[0].keys(), delimiter="\t", lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    if args.changes:
        with args.changes.open("w", encoding="utf-8", newline="") as out:
            writer = csv.writer(out, delimiter="\t", lineterminator="\n")
            writer.writerow(["style", "metric", "pairs", "meanDelta", "pairedSE"])
            writer.writerows(changes)


if __name__ == "__main__":
    main()

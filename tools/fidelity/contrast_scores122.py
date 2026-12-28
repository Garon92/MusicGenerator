"""Audit paired section probes and their existing measure.py diagnostics offline.

A digest covers all raw probe rows for a style in generator order. It excludes
the header and is not a fingerprint of a recording or of every individual note.
Proxy scores can move for untouched styles because separation uses a global
scale and is relative to each style's neighbour. They are not listener ratings.
"""
import argparse
import csv
import hashlib
import math
from pathlib import Path
from statistics import fmean

from report import TRAITS, index, musical_score

BATCHES = {0: (100, 'current'), 410: (40, 'fourth/app-fresh'), 2000: (100, 'fourth/study-app')}
TRIALS = {'A': 'score', 'B': 'score-b', 'C': 'score-c', 'D': 'score-d'}
TARGETS = {'popballad', 'flamenco'}


def sections(path, songs):
    """Check coverage against the already validated individual songs."""
    digests = {k: hashlib.sha256() for k in songs}
    counts = {k: dict(sections=0, bars=0, clash_bars=0) for k in songs}
    seen = {k: set() for k in songs}
    previous = None
    with path.open('rb') as file:
        header = next(file).strip().split(b'\t')
        if header[:6] != [b'style', b'seed', b'section', b'start', b'seconds', b'bars']:
            raise ValueError(f'Bad section columns in {path}')
        clash = header.index(b'clash')
        for line in file:
            fields = line.rstrip(b'\r\n').split(b'\t')
            if len(fields) != len(header):
                raise ValueError(f'Incomplete section in {path}')
            style, seed = fields[0].decode(), int(fields[1])
            current = (style, seed)
            if current != previous:
                if style not in songs or seed not in songs[style] or seed in seen[style]:
                    raise ValueError(f'Unexpected or repeated song {current} in {path}')
                previous = current
                seen[style].add(seed)
                elapsed = 0.
            start, length = float(fields[3]), float(fields[4])
            bars, clashes = int(fields[5]), int(fields[clash])
            if (not math.isclose(start, elapsed, abs_tol=.0001) or not math.isfinite(length)
                    or length <= 0 or bars < 1 or not 0 <= clashes <= bars):
                raise ValueError(f'Broken section sequence for {current} in {path}')
            elapsed += length
            digests[style].update(line)
            counts[style]['sections'] += 1
            counts[style]['bars'] += bars
            counts[style]['clash_bars'] += clashes
    if any(seen[k] != set(songs[k]) for k in songs):
        raise ValueError(f'Missing songs in {path}')
    return {k: dict(**counts[k], sha256=v.hexdigest()) for k, v in digests.items()}


def load(folder, start, count, styles):
    songs = musical_score(folder, count, start)
    rank = index(folder/'rank.tsv')
    if set(rank) != set(songs) or set(rank) != styles:
        raise ValueError(f'Incomplete catalogue in {folder}')
    probe = sections(folder/'probe.tsv', songs)
    for k, row in rank.items():
        score = fmean(songs[k].values())
        # rank.tsv stores separation to five decimals and proxy to four.
        estimate = (score + 20*float(row['separation'])) / 65 * 100
        proxy = float(row['proxy'])
        if not (0 <= proxy <= 100 and abs(estimate-proxy) < .00021):
            raise ValueError(f'Inconsistent proxy for {k} in {folder}')
        row.update(probe[k], musical45=round(score, 6))
    return rank


def save(path, rows):
    with path.open('w', encoding='utf-8', newline='') as file:
        writer = csv.DictWriter(file, fieldnames=rows[0], delimiter='\t', lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)


def compare(baseline, root, out):
    styles = set(index(TRAITS))
    if len(styles) != 150:
        raise ValueError('Expected 150 styles')
    scores, details, summary = [], [], []
    for start, (count, original) in BATCHES.items():
        ranks = {'RC4': load(baseline/original, start, count, styles)}
        for v, folder in TRIALS.items():
            ranks[v] = load(root/folder/str(start), start, count, styles)
        batch = dict(start=start, songs_per_style=count)
        for k in sorted(styles):
            row = dict(**batch, style=k)
            for v, rank in ranks.items():
                sample = rank[k]
                row[v+'_proxy'] = sample['proxy']
                row[v+'_sha256'] = sample['sha256']
                if k in TARGETS:
                    details.append(dict(**batch, version=v, **sample))
            scores.append(row)
        for v, rank in ranks.items():
            changed = sorted(k for k in styles if rank[k]['sha256'] != ranks['RC4'][k]['sha256'])
            if v != 'RC4' and set(changed) != TARGETS:
                raise ValueError(f'Unexpected affected styles in {v}/{start}: {changed}')
            summary.append(dict(**batch, version=v, styles=len(styles), songs=len(styles)*count,
                                sections=sum(r['sections'] for r in rank.values()),
                                same_as_RC4=len(styles)-len(changed), changed=','.join(changed),
                                proxy_mean=round(fmean(float(r['proxy']) for r in rank.values()), 6)))
    out.mkdir(parents=True, exist_ok=True)
    save(out/'scores.tsv', scores)
    save(out/'detail.tsv', details)
    save(out/'summary.tsv', summary)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path, help='RC4 experiment folder, .local/122d')
    parser.add_argument('root', type=Path, help='A/B/C experiment folder, .local/122e')
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    compare(args.baseline, args.root, args.out)

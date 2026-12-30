#!/usr/bin/env python3
"""Writes engine/src/balance.inc and engine/src/instruments.inc from what stem.cpp has measured. Usage: tables.py songs.tsv..."""
import collections
import csv
import math
import pathlib
import sys

import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
DRUMS = ('kick', 'snare', 'hats', 'cym', 'perc', 'timp')
BODY = ('comp', 'comp2', 'pad', 'arp', 'stab')
FIELDS = ('genre', 'seed', 'part', 'who', 'loud', 'share', 'patch', 'gain', 'hit', 'hold', 'strokes', 'key', 'tones', 'bank')


def read(paths):
    rows = []
    for path in paths:
        with open(path, encoding='utf-8') as file:
            for line in csv.reader(file, delimiter='\t'):
                row = dict(zip(FIELDS, line, strict=True))
                rows.append({k: v if k in ('genre', 'seed', 'part', 'who', 'patch', 'bank') else float(v) for k, v in row.items()})
    return rows


def together(levels):
    return 10 * math.log10(sum(10 ** (x / 10) for x in levels)) if levels else None


def mean(values):
    values = [x for x in values if x is not None]
    return sum(values) / len(values) if values else -99


def heard(player):
    """Over the whole song, not only where he plays."""
    return player['loud'] + 10 * math.log10(max(player['share'], .05))


def genres(rows):
    songs = collections.defaultdict(lambda: collections.defaultdict(dict))
    for row in rows:
        songs[row['genre']][row['seed']][row['part']] = row
    order = [line.split('\t')[0] for line in (ROOT / 'tools/fidelity/traits.tsv').read_text(encoding='utf-8').splitlines()[1:]]
    lines = ['// How loud everything is in the songs of every genre at a fixed gain, LUFS while it sounds (tools/balance): the whole band,',
             '// its drums, its bass, the players between the bass and the tune, and how far the tune and the voice are from the rest. -99 = none.']
    for genre in order:
        takes = list(songs[genre].values())

        def part(names):
            return mean(together([take[x]['loud'] for x in names if x in take and take[x]['share'] > .1]) for take in takes)

        def against(name):
            return mean(take[name]['loud'] - together([heard(p) for x, p in take.items() if x != name]) for take in takes if name in take and take[name]['share'] > .2)

        band = mean(together([heard(p) for p in take.values()]) for take in takes)
        numbers = (band, part(DRUMS), part(('bass',)), part(BODY), against('lead'), against('voice'))
        lines.append('{"%s", %s},' % (genre, ', '.join('%.1ff' % x for x in numbers)))
    return lines


def log(x):
    return math.log10(x + 1e-3)


def fit(rows, features, few=.6):
    """What is left for the instrument once the way it is played is taken off. Those with few songs stay near the average."""
    names = sorted({row['patch'] for row in rows})
    a = np.array([features(row) + [float(row['patch'] == name) for name in names] for row in rows])
    y = np.array([row['loud'] - row['gain'] for row in rows])
    k = a.shape[1] - len(names)
    solved = np.linalg.solve(a.T @ a + np.diag([.01] * k + [few] * len(names)), a.T @ (y - y.mean()))
    print('how it is played', np.round(solved[:k], 2), 'missed by %.2f dB' % (y - y.mean() - a @ solved).std())
    return {name: float(y.mean() + solved[k + i]) for i, name in enumerate(names)}


def instruments(rows):
    rows = [row for row in rows if row['share'] > .2]
    lines = ['// How loud an instrument is in general, before one counts how hard, how often and how long it is played (tools/balance), LUFS.']
    for job, parts, features in (
        ('', BODY, lambda r: [log(r['hit']), log(r['hold']), (r['key'] - 60) / 12, math.log10(r['tones'])]),
        ('solo ', ('lead',), lambda r: [log(r['hold']), (r['key'] - 60) / 12]),
        ('bass ', ('bass',), lambda r: [log(r['hit']), log(r['hold']), (r['key'] - 40) / 12]),
    ):
        found = fit([row for row in rows if row['part'] in parts], features)
        lines += ['{"%s%s", %.1ff},' % (job, name, level) for name, level in found.items()]
    return lines


if __name__ == '__main__':
    songs = read(sys.argv[1:])
    for file, lines in (('balance.inc', genres(songs)), ('instruments.inc', instruments(songs))):
        (ROOT / 'engine/src' / file).write_text('\n'.join(lines) + '\n', encoding='utf-8')

"""Reproduce the unlabeled web sampler using the two local mgen binaries.

Run from the root. The JSON manifest carries the public draw. For a fresh
draw use a new output directory. The relative level of the two recordings
is matched, then both get the same safety gain before encoding.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import math
from pathlib import Path
import random
import subprocess
import tempfile

import numpy as np
import soundfile
from genres import RATE, excerpt

MIXES = [
    'piano:20,pop:80', 'piano:50,pop:50', 'piano:80,pop:20',
    'industrial:25,techno:75', 'industrial:75,techno:25',
    'dnb:65,film:35', 'hiphop:40,swing:60', 'country:60,blues:40',
    'afrobeat:50,funk:50', 'techno:55,film:25,metal:20',
]


def draw(engine):
    names = {row[0]: row[1] for row in (line.split('\t') for line in
             subprocess.check_output([engine, '--list', '1'], text=True).splitlines())}
    assert len(names) == 50
    rng = random.SystemRandom()
    entries = []
    shared = {}
    for styles in [*names, *MIXES]:
        parts = [part.split(':') for part in styles.split(',')]
        label = ' + '.join(names[p[0]] + (' ' + p[1] + ' %' if len(p) > 1 else '') for p in parts)
        # A ratio series also shares the same piece seed and cue.
        group = tuple(p[0] for p in parts)
        seed, first = shared.setdefault(group, (rng.randrange(10**7, 2 * 10**9), rng.randint(8, 32)))
        entries.append(dict(styles=styles, label=label, mix=len(parts) > 1, seed=seed, bar=first, seconds=16))
    rng.shuffle(entries)
    return [dict(entry, file=f'{i + 1:02}.m4a') for i, entry in enumerate(entries)]


def render(entry, args):
    case = (entry['styles'], entry['seed'], entry['bar'])
    clips, scores = zip(*(excerpt(engine, case, entry['seconds']) for engine in (args.before, args.after)))
    pair = np.concatenate(clips)
    gain = min(1., 0.81 / np.max(np.abs(pair)))
    with tempfile.TemporaryDirectory() as work:
        wav, aac = Path(work) / 'pair.wav', Path(work) / 'pair.m4a'
        soundfile.write(wav, pair * gain, RATE, 'PCM_24')
        subprocess.run(['afconvert', wav, aac, '-f', 'm4af', '-d', 'aac', '-b', '160000',
                        '-q', '127', '-s', '2'], check=True)
        aac.replace(args.output / entry['file'])
    print(entry['file'], flush=True)
    return dict(entry, bpm=[round(s['bpm'], 1) for s in scores], start=[s['start'] for s in scores],
                lufs=round(-18 + 20 * math.log10(gain), 2))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before', type=Path)
    parser.add_argument('after', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--jobs', type=int, default=2)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    index = args.output / 'index.json'
    if not index.exists():
        index.write_text(json.dumps(draw(args.after), ensure_ascii=False, indent=2) + '\n')
    entries = json.loads(index.read_text())
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        result = list(pool.map(lambda entry: render(entry, args), entries))
    index.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n')


if __name__ == '__main__':
    main()

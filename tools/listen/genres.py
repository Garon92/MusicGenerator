"""Render listening reels with the same automatic settings as the app.

Run from the repository root with mgen builds as the two inputs. The
instrument bank comes from the current assets. Write a lossless WAV and
a JSON edit list for each requested reel. Requires pyloudnorm, soundfile
and numpy. No imported recordings or manual dials.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import subprocess
import tempfile

import numpy as np
import pyloudnorm
import soundfile


RATE = 48000
# Use identical seeds and bar numbers across releases. Tempo is automatic.
PAIRS = [('techno', 13, 19), ('dnb', 3, 43), ('metal', 7, 8), ('pop', 7, 8)]
MIXES = [
    ('piano:50,pop:50', 15, 8),
    ('piano:50,swing:50', 7, 8),
    ('dnb:60,film:40', 21, 43),
    ('metal:60,classical:40', 7, 27),
    ('swing:45,hiphop:55', 14, 8),
    ('folk:55,house:45', 18, 8),
    ('techno:60,film:25,metal:15', 13, 23),
    ('techno:20,dnb:80', 3, 7),
    ('techno:80,dnb:20', 3, 7),
    ('techno:55,industrial:45', 13, 20),
]
SONGS = {
    '25-techno': ('techno', 13, 266),
    '26-dnb': ('dnb', 3, 245),
    '27-klavir': ('piano:50,pop:50', 15, 268),
    '28-trojice': ('techno:60,film:25,metal:15', 13, 260),
}


def catalogue():
    ids = [line[1:].split('|')[0] for line in Path('engine/data/styles.inc').read_text().splitlines()
           if line.startswith('@') and '|' in line]
    if len(set(ids)) != 50:
        raise ValueError('Check genre order and names on the demo page')
    chosen = dict(techno=(21, 36), dnb=(14, 32), dubstep=(16, 16), futurebass=(28, 21),
                  house=(18, 20), garage=(7, 20), postrock=(28, 24), pop=(24, 21),
                  dub=(13, 18), soul=(13, 20), synthpop=(7, 10))
    return [(genre, *chosen.get(genre, (13 if i % 2 else 28, 10))) for i, genre in enumerate(ids)]


def excerpt(program, case, seconds):
    styles, seed, first = case
    with tempfile.TemporaryDirectory() as work:
        wav, log = Path(work)/'take.wav', Path(work)/'score.tsv'
        length = 20 + seconds + first * 2
        # A long intro in a slower tempo can put the cue later.
        for _ in range(3):
            subprocess.run([program, '--styles', styles, '--seed', str(seed),
                            '--bank', 'app/src/main/assets/bank', '--sec', str(length),
                            '--events', str(log), '--out', str(wav)], check=True,
                           capture_output=True)
            bars = [row.split('\t') for row in log.read_text().splitlines() if row.startswith('bar\t')]
            if len(bars) > first and float(bars[first][1]) + seconds < length:
                break
            length *= 2
        else:
            raise ValueError(f'Cannot reach cue for {case}')
        start = float(bars[first][1])
        clip, rate = soundfile.read(wav, start=round(start * RATE), frames=seconds * RATE)
    if rate != RATE or clip.shape != (seconds * RATE, 2):
        raise ValueError(f'Unexpected render length for {case}')
    clip[:96] *= np.linspace(0, 1, 96)[:, None]
    clip[-9600:] *= np.linspace(1, 0, 9600)[:, None]
    loudness = pyloudnorm.Meter(RATE).integrated_loudness(clip)
    if not np.isfinite(loudness):
        raise ValueError(f'Silent excerpt for {case}')
    return clip * 10 ** ((-18 - loudness) / 20), dict(styles=styles, seed=seed, bar=first,
        start=start, bpm=float(bars[first][5]), lufs=round(loudness, 2))


def whole_song(args, name):
    styles, seed, length = SONGS[name]
    with tempfile.TemporaryDirectory() as work:
        wav, log = Path(work)/'take.wav', Path(work)/'score.tsv'
        subprocess.run([args.after, '--styles', styles, '--seed', str(seed),
                        '--bank', 'app/src/main/assets/bank', '--sec', str(length),
                        '--events', str(log), '--out', str(wav)], check=True, capture_output=True)
        bars = [row.split('\t') for row in log.read_text().splitlines() if row.startswith('bar\t')]
        end = next((float(b[1]) for b in bars if int(b[2]) > 0), None)
        if end is None:
            raise ValueError(f'Increase render duration for {name}')
        clip, rate = soundfile.read(wav, frames=round(end * RATE))
    if rate != RATE or clip.shape != (round(end * RATE), 2):
        raise ValueError(f'Unexpected render length for {name}')
    # Keep the song's own dynamics. Fade only the tail before the next downbeat.
    fade = round(0.18 * RATE)
    clip[-fade:] *= np.linspace(1., 0., fade)[:, None]
    soundfile.write(args.output / (name + '.wav'), clip, RATE, 'PCM_24')
    index = [dict(styles=styles, seed=seed, bar=0, start=0, bpm=float(bars[0][5]),
                  offset=0, seconds=end)]
    (args.output / (name + '.json')).write_text(json.dumps(index, indent=2) + '\n')
    print(name, end, 'seconds', flush=True)


def make(args):
    reels = {'22-klub': (PAIRS, 16), '23-zanry': (catalogue(), 12), '24-mix': (MIXES, 16)}
    args.output.mkdir(parents=True, exist_ok=True)
    for name in args.reel or [*reels, *SONGS]:
        if name in SONGS:
            whole_song(args, name)
            continue
        examples, seconds = reels[name]
        builds = [args.before, args.after] if name == '22-klub' else [args.after]
        jobs = [(build, case, seconds) for case in examples for build in builds]
        with ThreadPoolExecutor(max_workers=2) as pool:
            takes = list(pool.map(lambda job: excerpt(*job), jobs))
        peak = max(np.max(np.abs(x)) for x, _ in takes)
        gain = min(1, 0.81 / peak)
        index = []
        with soundfile.SoundFile(args.output / (name + '.wav'), 'w', RATE, 2, 'PCM_24') as wav:
            for i, (clip, meta) in enumerate(takes):
                meta.update(offset=i * seconds, seconds=seconds)
                index.append(meta)
                wav.write(clip * gain)
        (args.output / (name + '.json')).write_text(json.dumps(index, indent=2) + '\n')
        print(name, len(index), len(index) * seconds, 'seconds', flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before')
    parser.add_argument('after')
    parser.add_argument('output', type=Path)
    parser.add_argument('reel', nargs='*')
    make(parser.parse_args())

"""Render the same settings on two mgen builds. Requires numpy, soundfile, pyloudnorm."""
import argparse
import json
from pathlib import Path
import random
import subprocess
import tempfile

import numpy as np
import pyloudnorm
import soundfile

# Style weights, seed, BPM and first bar (zero-based). Four bars per excerpt.
CASES = [
    ('piano:50,pop:50', 15, 96, 8),
    ('piano:50,swing:50', 7, 120, 8),
    ('pop:55,funk:45', 14, 120, 8),
    ('rock:50,film:50', 7, 120, 8),
    ('techno:50,classical:50', 18, 120, 8),
    ('piano:45,pop:45,funk:10', 15, 96, 8),
    ('lofi:55,swing:45', 45, 80, 8),
    ('funk:50,reggae:50', 27, 96, 8),
]
SR = 48000


def render(program, case, path):
    styles, seed, bpm, first = case
    bar = round(SR * 240 / bpm)
    cmd = [program, '--styles', styles, '--seed', str(seed), '--metre', '4',
           '--bpm', str(bpm), '--melody', '0.65', '--sec', str((first + 4) * bar // SR + 2),
           '--out', str(path)]
    subprocess.run(cmd, check=True)
    clip, rate = soundfile.read(path, start=first * bar, frames=4 * bar, always_2d=True)
    if rate != SR or clip.shape != (4 * bar, 2):
        raise ValueError(f'Unexpected render length or format for {styles}')
    # Keep the first transient. Taper only the edges of the cut.
    clip[:96] *= np.linspace(0, 1, 96)[:, None]
    clip[-4800:] *= np.linspace(1, 0, 4800)[:, None]
    return clip


def compare(args):
    clips, index = [], []
    meter = pyloudnorm.Meter(SR)
    order = random.Random(args.blind)
    position = 0
    with tempfile.TemporaryDirectory() as work:
        for i in args.cases:
            styles, seed, bpm, bar = CASES[i - 1]
            case = (styles, args.seed if args.seed is not None else seed, bpm, bar)
            pair = [('before', args.before), ('after', args.after)]
            if args.blind is not None:
                order.shuffle(pair)
            for version, program in pair:
                clip = render(program, case, Path(work) / 'clip.wav')
                loudness = meter.integrated_loudness(clip)
                if not np.isfinite(loudness):
                    raise ValueError(f'Silent clip for {case}')
                clips.append(clip * 10 ** (-loudness / 20))
                index.append(dict(start=position / SR, case=i, version=version, styles=styles,
                                  seed=case[1], bpm=bpm, bar=bar, original_lufs=round(loudness, 2)))
                position += len(clip)
    # Match integrated loudness globally with headroom, without compression.
    track = np.concatenate(clips)
    track *= min(10 ** (-18 / 20), 0.80 / np.max(np.abs(track)))
    soundfile.write(args.output, track, SR, subtype='PCM_24')
    args.output.with_suffix('.json').write_text(json.dumps(index, indent=2) + '\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before')
    parser.add_argument('after')
    parser.add_argument('output', type=Path)
    parser.add_argument('--cases', type=int, nargs='+', choices=range(1, len(CASES) + 1),
                        default=range(1, len(CASES) + 1))
    parser.add_argument('--seed', type=int, help='Override the song seed in every pair')
    parser.add_argument('--blind', type=int, help='Shuffle each pair with this seed. Read the JSON key after listening.')
    compare(parser.parse_args())

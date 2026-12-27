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
# Isolate the same players on both builds. The last column selects the
# channel numbers from compose.h, an empty selection keeps both piano hands.
INSTRUMENTS = [
    ('piano:50,pop:50', 15, 96, 4, ''),
    ('folk', 8, 96, 4, '6'),
    ('tango', 12, 120, 4, '6'),
    ('classical', 12, 120, 4, '10'),
    ('rock', 7, 120, 4, '0,1,2,3,4'),
    ('jazzballad', 1, 80, 4, '0,1,2,3,4,5'),
]
SR = 48000


def render(program, case, path, bank, solo, events):
    styles, seed, bpm, first = case
    bar = round(SR * 240 / bpm)
    cmd = [program, '--styles', styles, '--seed', str(seed), '--metre', '4',
           '--bpm', str(bpm), '--melody', '0.65', '--sec', str((first + 4) * bar // SR + 2),
           '--out', str(path)]
    if bank:
        cmd += ['--bank', bank]
    if solo:
        cmd += ['--solo', solo]
    if events:
        cmd += ['--events', str(events)]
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
    examples = INSTRUMENTS if args.instruments else CASES
    with tempfile.TemporaryDirectory() as work:
        for i in args.cases or range(1, len(examples) + 1):
            styles, seed, bpm, bar, *channels = examples[i - 1]
            solo = channels[0] if channels else ''
            case = (styles, args.seed if args.seed is not None else seed, bpm, bar)
            pair = [('before', args.before, args.before_bank), ('after', args.after, args.after_bank)]
            if args.blind is not None:
                order.shuffle(pair)
            for version, program, bank in pair:
                events = Path(work) / version if args.instruments else None
                clip = render(program, case, Path(work) / 'clip.wav', bank, solo, events)
                loudness = meter.integrated_loudness(clip)
                if not np.isfinite(loudness):
                    raise ValueError(f'Silent clip for {case}')
                clips.append(clip * 10 ** (-loudness / 20))
                index.append(dict(start=position / SR, case=i, version=version, styles=styles,
                                  seed=case[1], bpm=bpm, bar=bar, original_lufs=round(loudness, 2)))
                position += len(clip)
            if args.instruments and (Path(work) / 'before').read_bytes() != (Path(work) / 'after').read_bytes():
                raise ValueError(f'The scores differ for {case}')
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
    parser.add_argument('--before-bank', help='Directory with .mgi files for the first build')
    parser.add_argument('--after-bank', help='Directory with .mgi files for the second build')
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--cases', type=int, nargs='+', choices=range(1, len(CASES) + 1))
    mode.add_argument('--instruments', action='store_true', help='Compare the sound banks on identical notes')
    parser.add_argument('--seed', type=int, help='Override the song seed in every pair')
    parser.add_argument('--blind', type=int, help='Shuffle each pair with this seed. Read the JSON key after listening.')
    compare(parser.parse_args())

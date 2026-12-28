"""One offline HTML comparison from a local mgen + app/src/main/assets/bank.

From the project root using the dependencies for panel/clips.py:
  python tools/fidelity/mixtures/build.py --build build/rc --out build/mix.html
Use --index for a fresh run and --version to label a build without Gradle sources.
"""
import argparse
import base64
import csv
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
for key in ('OMP_NUM_THREADS', 'OPENBLAS_NUM_THREADS', 'VECLIB_MAXIMUM_THREADS'):
    os.environ[key] = '1'
import numpy as np
import soundfile as sf

HERE = Path(__file__).resolve().parent
PAIRS = [('piano', 'pop'), ('techno', 'dnb'), ('edm', 'flamenco'),
         ('deephouse', 'punk'), ('ambient', 'flamenco'), ('garage', 'ragtime')]
WEIGHTS = (100, 75, 50, 25, 0)
SECONDS, CUE, RATE = 20, 8, 48000


def render(program, bank, styles, seed, folder):
    wav, log = folder/'piece.wav', folder/'events.tsv'
    # Keep automatic tempo. Prefer the first chorus or drop after the
    # introduction, skipping the very short opening hook of some forms.
    for seconds in (92, 192, 300):
        subprocess.run([program, '--bank', bank, '--styles', styles, '--seed', str(seed),
                        '--sec', str(seconds), '--events', log, '--out', wav], check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
        with log.open() as f:
            events = list(csv.reader(f, delimiter='\t'))
        bars = [r for r in events if r[0] == 'bar']
        peak = next((r for r in bars if r[2] == '0' and r[3] in ('b', 'd')
                     and r[4] == '0' and float(r[1]) >= 13), None)
        if peak is None or float(peak[1])+SECONDS-CUE+1 > seconds:
            continue
        start = float(peak[1])-CUE
        if any(r[2] != '0' and float(r[1]) < start+SECONDS for r in bars):
            raise ValueError(f'Clip crosses a song boundary for {styles}')
        pcm, rate = sf.read(wav, start=round(start*RATE), frames=SECONDS*RATE)
        if rate != RATE or pcm.shape != (SECONDS*RATE, 2) or not np.isfinite(pcm).all():
            raise ValueError(f'Invalid audio for {styles}')
        # Compare actual notation, ignoring volume and tempo. A gain or
        # playback speed change alone must not qualify as a different piece.
        notes = []
        offset = -bars.index(peak)-1
        for r in events:
            if r[0] == 'bar':
                offset += 1
                if r[2] != '0' or offset >= 3:
                    break
            elif r[0] == 'note' and offset >= -2:
                notes.append([offset, *r[1:5], *r[6:]])
        if not notes:
            raise ValueError(f'No notes around the transition for {styles}')
        stamp = sha256(json.dumps(notes).encode()).hexdigest()
        return pcm, stamp, dict(bpm=float(peak[5]), section=peak[3])
    raise ValueError(f'No transition to a first peak for {styles}')


def generate(build, fidelity, first, version, folder):
    sys.path.insert(0, str(fidelity/'panel'))
    from clips import encode
    from seal import build as signature
    if not version:
        gradle = (build/'app/build.gradle.kts').read_text(encoding='utf-8')
        version = re.search(r'versionName\s*=\s*"([^"]+)"', gradle)[1]
    bank = build/'app/src/main/assets/bank'
    before = signature(build)
    with (fidelity/'traits.tsv').open(encoding='utf-8-sig') as f:
        names = {r['style']:r['name'] for r in csv.DictReader(f, delimiter='\t')}
    data = dict(version=version, duration=SECONDS, cue=CUE, pairs=[])
    scores, recordings = set(), set()
    for i, (a, b) in enumerate(PAIRS):
        seed = 975731 + 7919*(first+i)
        items = []
        for left in WEIGHTS:
            styles = a if left == 100 else b if not left else f'{a}:{left},{b}:{100-left}'
            pcm, stamp, meta = render(build/'mgen', bank, styles, seed, folder)
            if stamp in scores:
                raise ValueError(f'Repeated score for {styles}')
            scores.add(stamp)
            items.append((pcm, dict(**meta, left=left, file=f'{left}.mp3')))
            print(styles, seed, meta['bpm'], meta['section'], flush=True)
        group = dict(names=[names[a], names[b]], seed=seed, clips=[])
        # Reuse the panel's constant gain per recording, including the
        # decoded MP3 check for <=0.2 LU spread across all five recordings.
        encoded = encode(items, folder)
        for meta in encoded:
            raw = (folder/meta['file']).read_bytes()
            digest = sha256(raw).digest()
            if digest in recordings:
                raise ValueError('Repeated recording')
            recordings.add(digest)
            samples, sr = sf.read(folder/meta['file'])
            if sr != RATE or samples.shape != (SECONDS*RATE, 2):
                raise ValueError('Incorrect MP3 format')
            bins = np.max(np.abs(samples).reshape(200, -1), axis=1)
            wave = np.rint(100*np.sqrt(bins/np.max(bins))).astype(int).tolist()
            group['clips'].append(dict(left=meta['left'], bpm=meta['bpm'], section=meta['section'],
                                       wave=wave, audio=base64.b64encode(raw).decode('ascii')))
        print('LUFS', [round(r['lufs'], 3) for r in encoded],
              'max peak', round(max(r['peak'] for r in encoded), 4), flush=True)
        data['pairs'].append(group)
    if signature(build) != before:
        raise ValueError('Generator or instrument bank changed during rendering')
    return data


def write(out, data):
    template = (HERE/'player.html').read_text(encoding='utf-8')
    if template.count('__PAYLOAD__') != 1:
        raise ValueError('Unexpected template')
    payload = json.dumps(data, ensure_ascii=False, separators=(',', ':')).replace('<', '\\u003c')
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as temp:
        target = Path(temp)/'mix.html'
        target.write_text(template.replace('__PAYLOAD__', payload), encoding='utf-8')
        target.replace(out)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--index', type=int, default=4401)
    parser.add_argument('--version')
    parser.add_argument('--fidelity-dir', type=Path, default=HERE.parent)
    args = parser.parse_args()
    if not 0 <= args.index < 250000 or args.out.suffix.lower() != '.html':
        parser.error('Supply a nonnegative index below 250000 and an HTML output path')
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.out.parent) as scratch:
        data = generate(args.build.resolve(), args.fidelity_dir.resolve(), args.index,
                        args.version, Path(scratch))
        write(args.out, data)

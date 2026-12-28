"""Build offline blind comparisons of original generator output. No downloads."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
from hashlib import sha256
import json
import os
from pathlib import Path
import random
import subprocess
import tempfile

import numpy as np
import pyloudnorm
import soundfile as sf

RATE = 48000
SECONDS = 16
HERE = Path(__file__).resolve().parent


def inputs(program, bank):
    found = sorted(bank.glob('*.mgi'))
    if not found:
        raise ValueError(f'No bank in {bank}')
    revision = sha256(program.read_bytes())
    for item in found:
        revision.update(item.name.encode())
        revision.update(item.read_bytes())
    return revision.hexdigest()


def case(style):
    # Independent of the render and of either composer's arrangement.
    key = sha256(('listen-121-' + style).encode()).digest()
    return int.from_bytes(key[:4], 'big') % 2000000000 + 1, 12 + 4 * (key[4] % 3)


def excerpt(program, bank, style, seed, first):
    with tempfile.TemporaryDirectory() as work:
        wav, log = Path(work)/'take.wav', Path(work)/'score.tsv'
        length = 20 + SECONDS + first*2
        for _ in range(3):
            run = subprocess.run([program, '--bank', bank, '--styles', style, '--seed', str(seed),
                                  '--sec', str(length), '--events', log, '--out', wav], capture_output=True)
            if run.returncode:
                raise RuntimeError(f'{style} failed in {program}: {run.stderr.decode(errors="replace")}')
            bars = [s.split('\t') for s in log.read_text().splitlines() if s.startswith('bar\t')]
            if len(bars) > first and float(bars[first][1])+SECONDS < length:
                break
            length *= 2
        else:
            raise ValueError(f'{style} did not reach cue')
        start = float(bars[first][1])
        if any(int(b[2]) != 0 and float(b[1]) < start+SECONDS for b in bars):
            raise ValueError(f'Second composition in excerpt: {style}')
        clip, rate = sf.read(wav, start=round(start*RATE), frames=SECONDS*RATE)
        if rate != RATE or clip.shape != (SECONDS*RATE, 2):
            raise ValueError(f'Wrong length: {style}')
    return clip, dict(start=start, bpm=float(bars[first][5]), section=bars[first][3])


def read_clip(path):
    clip, rate = sf.read(path)
    if rate != RATE or clip.shape != (SECONDS*RATE, 2) or not np.isfinite(clip).all():
        raise ValueError(f'Broken excerpt {path}')
    return clip


def baseline(cache, args, style, seed, first):
    wav = cache / f'{style}-{seed}-{first}.flac'
    meta = wav.with_suffix('.json')
    if not (wav.exists() and meta.exists()):
        clip, info = excerpt(args.base, args.bank, style, seed, first)
        # mgen emits 16-bit PCM, so this cache adds no loss.
        temp = wav.with_suffix('.new.flac')
        sf.write(temp, clip, RATE, subtype='PCM_16')
        temp.replace(wav)
        meta.write_text(json.dumps(info))
    return read_clip(wav), json.loads(meta.read_text())


def loudness(clip):
    measured = float(pyloudnorm.Meter(RATE).integrated_loudness(clip))
    if not np.isfinite(measured):
        raise ValueError('Silent clip')
    return measured


def normalize(clip):
    clip[:96] *= np.linspace(0, 1, 96)[:, None]
    clip[-9600:] *= np.linspace(1, 0, 9600)[:, None]
    clip *= 10**((-18-loudness(clip))/20)
    return clip


def waveform(clip):
    # Each bar represents the RMS of ~222 ms of the decoded, audible clip.
    # Scale to the 95th percentile so a single loud hit does not hide the rest.
    rms = np.array([np.sqrt(np.mean(group*group)) for group in np.array_split(clip, 72)])
    return np.clip(np.rint(19*rms/max(1e-8, np.percentile(rms, 95))), 1, 20).astype(int).tolist()


def matched_mp3(clips, paths):
    # Preserve the dynamic contour. One gain for each whole excerpt, then
    # identical headroom for both. Check the actual decoded output.
    clips = [normalize(c) for c in clips]
    scale = min(1., .80/max(np.max(np.abs(c)) for c in clips))
    for _ in range(3):
        for path, c in zip(paths, clips):
            sf.write(path, c*scale, RATE, format='MP3', bitrate_mode='CONSTANT', compression_level=.55)
        decoded = [read_clip(p) for p in paths]
        peak = max(np.max(np.abs(c)) for c in decoded)
        levels = [loudness(c) for c in decoded]
        if peak <= .985 and abs(levels[0]-levels[1]) <= .2:
            return [dict(lufs=round(level, 3), wave=waveform(c)) for c, level in zip(decoded, levels)]
        if peak > .985:
            scale *= .94/peak
        for c, x in zip(clips, levels):
            c *= 10**((min(levels)-x)/20)
    raise ValueError(f'Cannot match levels {paths} {levels} peak {peak}')


def render(row, args, cache, out):
    style = row['style']
    seed, first = case(style)
    one, before = baseline(cache, args, style, seed, first)
    if args.base_only:
        print(style, 'cached', flush=True)
        return
    two, after = excerpt(args.candidate, args.candidate_bank, style, seed, first)
    # The names, modification order and browser transport expose no version.
    paths = [out / (os.urandom(10).hex()+'.mp3') for _ in range(2)]
    flip = random.SystemRandom().randrange(2)
    versions = [(one, before, 0), (two, after, 1)][::1-2*flip]
    stats = matched_mp3([item[0] for item in versions], paths)
    tracks = [dict(file=f'zvuk/{path.name}', version=index, **stat, **meta)
              for (_, meta, index), stat, path in zip(versions, stats, paths)]
    print(style, round(abs(tracks[0]['lufs']-tracks[1]['lufs']), 3), flush=True)
    fields = ('style', 'name', 'family', 'core', 'contrast', 'avoid', 'probe', 'metric')
    return dict(seed=seed, first=first, tracks=tracks, **{k: row[k] for k in fields})


def write_index(path, data):
    encoded = json.dumps(data, ensure_ascii=False, separators=(',', ':')).replace('<', r'\u003c')
    html = (HERE/'template.html').read_text(encoding='utf-8').replace('__GALLERY__', encoded)
    path.write_text(html, encoding='utf-8')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base', type=Path, required=True)
    parser.add_argument('--bank', type=Path, required=True, help='Snapshot matching --base')
    parser.add_argument('--candidate', type=Path)
    parser.add_argument('--candidate-bank', type=Path, default=Path('app/src/main/assets/bank'))
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--base-only', action='store_true', help='Cache old excerpts without a second build')
    parser.add_argument('--styles', nargs='+', help='Subset for smoke tests only')
    parser.add_argument('--labels', nargs=2, default=['1.20.0', 'Nová verze'])
    parser.add_argument('--jobs', type=int, default=2)
    args = parser.parse_args()
    if not args.candidate and not args.base_only:
        parser.error('Supply --candidate or --base-only')
    with (HERE.parent/'traits.tsv').open(encoding='utf-8-sig') as f:
        rows = list(csv.DictReader(f, delimiter='\t'))
    styles = {r['style'] for r in rows}
    if len(styles) != 150 or len(rows) != len(styles):
        parser.error('Expected 150 unique styles')
    for program in ([args.base] if args.base_only else [args.base, args.candidate]):
        catalog = subprocess.check_output([program, '--list', '1'], text=True).splitlines()
        if {s.split('\t')[0] for s in catalog} != styles:
            parser.error(f'Catalog does not match {program}')
    if args.styles:
        if not set(args.styles) <= styles:
            parser.error('Unknown style')
        rows = [r for r in rows if r['style'] in args.styles]
    signature = inputs(args.base, args.bank)
    cache = args.out.with_name(args.out.name+'-cache') / signature
    cache.mkdir(parents=True, exist_ok=True)
    if args.base_only:
        with ThreadPoolExecutor(args.jobs) as pool:
            list(pool.map(lambda row: render(row, args, cache, None), rows))
        return
    current = inputs(args.candidate, args.candidate_bank)
    out = args.out / 'zvuk'
    out.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=args.out) as folder:
        work = Path(folder)
        with ThreadPoolExecutor(args.jobs) as pool:
            results = list(pool.map(lambda row: render(row, args, cache, work), rows))
        if current != inputs(args.candidate, args.candidate_bank):
            raise ValueError('Candidate changed while rendering')
        data = dict(tracks=results, labels=args.labels, edition=os.urandom(12).hex())
        write_index(work/'index.html', data)
        for file in work.glob('*.mp3'):
            file.replace(out/file.name)
        (work/'index.html').replace(args.out/'index.html')
        print(len(results), 'matched pairs in', args.out/'index.html')


if __name__ == '__main__':
    main()

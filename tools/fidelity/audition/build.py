"""Build one self-contained Czech audition page from three local generators.

Example from the project root (same Python dependencies as panel/clips.py):
  python tools/fidelity/audition/build.py --a builds/a --b builds/b --d builds/d \
    --a-label 1.0 --b-label 1.1 --d-label 1.2 --out build/comparison.html

Each build contains mgen, probe (tools/fidelity/sections.cpp) and optionally its
own app/src/main/assets/bank. Supply --a-bank, --b-bank or --d-bank otherwise.
Only the HTML is portable. Keep optional work files outside the published tree.
"""
import argparse
import base64
import csv
from hashlib import sha256
import io
import json
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
for key in ('OMP_NUM_THREADS', 'OPENBLAS_NUM_THREADS', 'VECLIB_MAXIMUM_THREADS'):
    os.environ[key] = '1'
import numpy as np
import soundfile as sf

HERE = Path(__file__).resolve().parent
STYLES = ['dnb', 'garage', 'punk', 'flamenco', 'ragtime', 'chiptune', 'videogamemusic']
BANK = Path('app/src/main/assets/bank')
SECONDS, CUE, RATE = 24, 8, 48000


def digest(raw):
    return sha256(raw).hexdigest()


def signature(build, bank):
    h = sha256()
    assets = sorted(bank.glob('*.mgi'))
    if not assets:
        raise ValueError(f'No bank in {bank}')
    for path in [build/'probe', build/'mgen', *assets]:
        h.update(path.name.encode())
        h.update(sha256(path.read_bytes()).digest())
    return h.hexdigest()


def inspect(build, index, seed):
    data = subprocess.check_output([build/'probe', '1', str(index)], text=True)
    rows = list(csv.DictReader(io.StringIO(data), delimiter='\t'))
    result = {}
    for style in STYLES:
        # Select by section before rendering. Keep the same musical change even
        # when the actual tempo differs. Never choose by loudness or ratings.
        target = 'd' if style == 'dnb' else 'b'
        choices = [r for r in rows if r['style'] == style and int(r['seed']) == seed
                   and r['section'] == target and float(r['start']) >= 13]
        if not choices:
            raise ValueError(f'Missing section {target} in {style} for index {index}')
        result[style] = choices[0]
    return result


def excerpt(build, bank, cache, stamp, style, seed, cue):
    expected = float(cue['start'])
    key = digest(f'v1|{stamp}|{seed}|{style}|{cue["section"]}|{expected}|{SECONDS}|{CUE}'.encode())
    raw = cache/(key+'.npz')
    if not raw.exists():
        with tempfile.TemporaryDirectory(dir=cache) as tmp:
            wav, log = Path(tmp)/'clip.wav', Path(tmp)/'events.tsv'
            subprocess.run([build/'mgen', '--bank', bank, '--styles', style, '--seed', str(seed),
                            '--sec', str(math.ceil(expected+SECONDS-CUE+1)),
                            '--events', log, '--out', wav], check=True, stdout=subprocess.DEVNULL)
            with log.open() as f:
                bars = [r for r in csv.reader(f, delimiter='\t') if r[0] == 'bar']
            found = [r for r in bars if r[2] == '0' and r[3] == cue['section'] and r[4] == '0'
                     and abs(float(r[1])-expected) < .02]
            if len(found) != 1:
                raise ValueError(f'Score and rendered cue disagree for {style}')
            at = round(float(found[0][1])*RATE)
            start = at-CUE*RATE
            if start < 0 or any(r[2] != '0' and float(r[1]) < start/RATE+SECONDS for r in bars):
                raise ValueError(f'Incomplete excerpt for {style}')
            pcm, sr = sf.read(wav, start=start, frames=SECONDS*RATE, dtype='int16')
            if sr != RATE or pcm.shape != (SECONDS*RATE, 2):
                raise ValueError('Incorrect render length')
            saved = Path(tmp)/'clip.npz'
            np.savez(saved, pcm=pcm, at=at, bpm=float(found[0][5]))
            saved.replace(raw)
    with np.load(raw, allow_pickle=False) as x:
        pcm = x['pcm'].astype(float)/32768.
        at, bpm = int(x['at'])/RATE, float(x['bpm'])
        if (pcm.shape != (SECONDS*RATE, 2) or not np.isfinite(pcm).all()
                or abs(at-expected) >= .02 or not math.isfinite(bpm)):
            raise ValueError('Corrupt cache')
        return pcm, dict(section=cue['section'], at=at, bpm=bpm)


def pack(result, work, out):
    # Allow-list public information. Never embed build fingerprints, local
    # paths, temporary filenames, generator logs, or listener data.
    page = {k:result[k] for k in ('index', 'seed', 'versions', 'duration', 'cue')}
    page['styles'] = []
    for group in result['styles']:
        trio = []
        for clip in group['clips']:
            raw = (work/clip['file']).read_bytes()
            if digest(raw) != clip['sha256']:
                raise ValueError('Encoding no longer matches manifest')
            trio.append(dict(version=clip['version'], sha256=clip['sha256'], wave=clip['wave'],
                             audio=base64.b64encode(raw).decode('ascii')))
        page['styles'].append(dict(id=group['id'], name=group['name'], clips=trio))
    # Keep local ratings separate for different labels, seeds or audio content.
    page['id'] = digest(json.dumps(page, sort_keys=True, separators=(',', ':')).encode())[:20]
    result['id'] = page['id']
    template = (HERE/'player.html').read_text(encoding='utf-8')
    if template.count('__PAYLOAD__') != 1:
        raise ValueError('Unexpected template')
    data = json.dumps(page, ensure_ascii=False, separators=(',', ':')).replace('<', '\\u003c')
    (work/'manifest.json').write_text(json.dumps(result, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    # Replace the output only after all 21 excerpts and the template pass.
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as tmp:
        target = Path(tmp)/'audition.html'
        target.write_text(template.replace('__PAYLOAD__', data), encoding='utf-8')
        target.replace(out)
    print(out)


def build(args, work, cache):
    sys.path.insert(0, str(args.fidelity_dir/'panel'))
    from clips import encode
    builds = {k:getattr(args, k.lower()).resolve() for k in 'ABD'}
    banks = {k:(getattr(args, k.lower()+'_bank') or path/BANK).resolve() for k, path in builds.items()}
    labels = {k:getattr(args, k.lower()+'_label') for k in builds}
    seed = 975731 + args.index*7919

    def signatures():
        return {k:signature(path, banks[k]) for k, path in builds.items()}

    stamps = signatures()
    cues = {k:inspect(path, args.index, seed) for k, path in builds.items()}
    with (args.fidelity_dir/'traits.tsv').open(encoding='utf-8-sig') as f:
        names = {r['style']:r['name'] for r in csv.DictReader(f, delimiter='\t')}
    result = dict(index=args.index, seed=seed, inputs=stamps, versions=labels,
                  duration=SECONDS, cue=CUE, styles=[])
    cache.mkdir(parents=True, exist_ok=True)
    (work/'mp3').mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=work) as temp:
        for style in STYLES:
            trio = []
            for key, path in builds.items():
                print(style, key, 'at', cues[key][style]['start'], flush=True)
                x, m = excerpt(path, banks[key], cache, stamps[key], style, seed, cues[key][style])
                trio.append((x, dict(m, version=key, file=key+'.mp3')))
            clips = encode(trio, Path(temp))
            for clip in clips:
                p = Path(temp)/clip['file']
                clip['sha256'] = digest(p.read_bytes())
                clip['file'] = 'mp3/'+clip['sha256'][:24]+'.mp3'
                x, sr = sf.read(p)
                if sr != RATE or x.shape != (SECONDS*RATE, 2):
                    raise ValueError('Broken MP3')
                rms = np.sqrt(np.mean(x.reshape(240, -1)**2, axis=1))
                clip['wave'] = np.rint(100*rms/max(rms)).astype(int).tolist()
                p.replace(work/clip['file'])
            result['styles'].append(dict(id=style, name=names[style], clips=clips))
            print('  LUFS', *(round(m['lufs'], 3) for m in clips), flush=True)
    if signatures() != stamps:
        raise RuntimeError('Generator or bank changed during rendering')
    pack(result, work, args.out)


def public_label(value):
    if not 1 <= len(value) <= 24 or not all(c.isalnum() or c in '.-+_ ' for c in value) or not value.strip():
        raise argparse.ArgumentTypeError('Use a short public version label without paths or URLs')
    return value.strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for k in 'abd':
        parser.add_argument('--'+k, type=Path, required=True, help='Directory containing mgen and probe')
        parser.add_argument('--'+k+'-bank', type=Path, help='Override the bank of this generator')
        parser.add_argument('--'+k+'-label', type=public_label, default=k.upper(), help='Public version name')
    parser.add_argument('--index', type=int, default=3000, help='Same score index for all three builds')
    parser.add_argument('--out', type=Path, required=True, help='Single HTML file to create or replace')
    parser.add_argument('--work', type=Path, help='Keep local manifest and MP3 files in this directory')
    parser.add_argument('--cache', type=Path, help='Reuse raw excerpts across builds in this directory')
    parser.add_argument('--fidelity-dir', type=Path, default=HERE.parent, help='Path to tools/fidelity')
    args = parser.parse_args()
    if not 0 <= args.index <= (2**31-1-975731)//7919:
        parser.error('Invalid score index')
    if args.out.suffix.lower() != '.html':
        parser.error('--out must end in .html')
    for path in (args.out, args.work, args.cache):
        if path and path.resolve().is_relative_to(HERE):
            parser.error('Keep output and temporary data outside the audition source directory')
    if not (args.fidelity_dir/'panel/clips.py').is_file():
        parser.error('Locate panel/clips.py with --fidelity-dir')
    with tempfile.TemporaryDirectory() as tmp:
        build(args, args.work or Path(tmp)/'work', args.cache or Path(tmp)/'cache')


if __name__ == '__main__':
    main()

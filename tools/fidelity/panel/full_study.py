"""Private full-catalogue study. Two rounds, two different artists per style.

This helper never stages, uploads or rates material. The signed-off controls
are local. Use the existing pilot path for any incomplete collection.
"""
import argparse
from collections import defaultdict
import csv
from pathlib import Path
import tempfile
from types import SimpleNamespace

import soundfile as sf
from clips import generate, TRAITS, LENGTH, RATE
from evaluate import load_studies
from seal import build, references_for, registry, round_seed

BANK = 'app/src/main/assets/bank'
ROUNDS = (0, 1)


def labels():
    with TRAITS.open(encoding='utf-8-sig') as source:
        ids = [r['style'] for r in csv.DictReader(source, delimiter='\t')]
    if len(set(ids)) != 150 or len(ids) != 150:
        raise ValueError('Expected exactly 150 distinct styles')
    return ids


def sources(root, styles):
    """Check all choices *before* opening a generator or creating a study."""
    if (root/'PILOT.json').exists():
        raise ValueError('Pilot controls must not be used in a full study')
    selection = {}
    seen = set()
    for number in ROUNDS:
        plan = references_for(root, styles, number)
        missing = sorted(set(styles) - set(plan))
        if missing:
            raise ValueError(f'Round {number}: missing controls for {len(missing)} styles, including {missing[:5]}')
        for style, (wav, info) in plan.items():
            meta = sf.info(wav)
            if meta.samplerate != RATE or meta.channels != 2 or meta.frames < LENGTH:
                raise ValueError(f'Round {number}: expected 56s stereo at 48 kHz for {style}')
            if info['source'] in seen:
                raise ValueError(f'Repeated control audio at {style} in round {number}')
            seen.add(info['source'])
            if number and selection[0, style]['artist'] == info['artist']:
                raise ValueError(f'Repeated artist for {style}')
            selection[number, style] = info
    return selection


def confirm(clips, styles, expected):
    by_style = defaultdict(list)
    if len({r['sha256'] for r in clips}) != len(clips):
        raise ValueError('Repeated study recording')
    for item in clips:
        by_style[item['style'], item['group']].append(item)
    if set(by_style) != {(k,g) for k in styles for g in ('candidate','base','reference')}:
        raise ValueError('Incomplete study groups')
    for (style, group), items in by_style.items():
        if len(items) != len(ROUNDS) or len({r['sha256'] for r in items}) != len(ROUNDS):
            raise ValueError(f'Expected two distinct recordings of {style} in {group}')
        if group == 'reference':
            if any(any(r.get(k)!=v for k,v in expected[i,style].items()) for i,r in enumerate(items)):
                raise ValueError(f'Unexpected source or order for {style}')
        elif [r['seed'] for r in items] != [round_seed(style,i) for i in ROUNDS]:
            raise ValueError(f'Unexpected starting points for {style}')


def run(args):
    styles = labels()
    expected = sources(args.references, styles)
    if args.check_only:
        print(f'{len(expected)} controls available. No studies generated.')
        return
    if not all((args.base, args.candidate, args.out, args.cache)) or args.jobs < 1:
        raise ValueError('Provide two builds, an output path, a cache path and at least one worker')
    if args.out.exists() or args.out.is_symlink():
        raise FileExistsError(args.out)
    if args.out.resolve() in args.cache.resolve().parents or args.out.resolve() == args.cache.resolve():
        raise ValueError('Keep cache outside the sealed study')
    baseline, candidate = build(args.base), build(args.candidate)
    if baseline == candidate:
        raise ValueError('Identical builds')
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.out.parent) as temp:
        dest = Path(temp)/'private'
        dest.mkdir(mode=0o700)
        files = []
        for number in ROUNDS:
            folder = dest/f'round-{number}'
            generate(SimpleNamespace(base=args.base/'mgen', bank=args.base/BANK,
                                     candidate=args.candidate/'mgen', candidate_bank=args.candidate/BANK,
                                     references=args.references, cache=args.cache,
                                     jobs=args.jobs, round=number, out=folder))
            record = registry(folder,args.base,args.candidate,references=args.references,number=number)
            if record['builds']['base'] != baseline or record['builds']['candidate'] != candidate:
                raise ValueError('Generator inputs changed between rounds')
            files.append(folder/'private.json')
        confirm(load_studies(files, args.candidate), styles, expected)
        if args.out.exists() or args.out.is_symlink():
            raise FileExistsError(args.out)
        dest.rename(args.out)
    print('Two private rounds sealed. No answers collected and no files published.')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--references', type=Path, required=True)
    p.add_argument('--check-only',action='store_true')
    for name in ('base','candidate','cache','out'):
        p.add_argument('--'+name, type=Path)
    p.add_argument('--jobs', type=int, default=1)
    run(p.parse_args())

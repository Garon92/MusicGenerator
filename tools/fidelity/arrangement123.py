"""Compare complete Composer records from arrangement122.cpp to release 1.22.

Automatic solo settings, two fixed seeds per style. Matching records include
the mix and automation at the engine boundary, not the resulting PCM.
"""
import argparse
import csv
import hashlib
from pathlib import Path
import re
import subprocess
from tempfile import NamedTemporaryFile


HERE = Path(__file__).resolve().parent
REFERENCE = HERE.parents[1] / 'docs/fidelity/122-release/arrangement.tsv'
TRAITS = HERE / 'traits.tsv'
FIRST, COUNT = 410, 2


def baseline(targets):
    with TRAITS.open() as f:
        styles = {r['style'] for r in csv.DictReader(f, delimiter='\t')}
    if len(styles) != 150:
        raise ValueError('incomplete catalogue')
    if targets - styles:
        raise ValueError(f'unknown targets: {sorted(targets - styles)}')
    expected = {(k, str(975731 + 7919 * i)) for k in styles for i in range(FIRST, FIRST + COUNT)}
    previous = {}
    with REFERENCE.open() as f:
        for r in csv.DictReader(f, delimiter='\t'):
            key = r['style'], r['seed']
            digest = r['touch_sha256']
            if key not in expected or key in previous or not re.fullmatch('[a-f0-9]{64}', digest or ''):
                raise ValueError(f'invalid or duplicate 1.22 record: {key}')
            previous[key] = digest
    if expected - previous.keys():
        raise ValueError(f'missing 1.22 records: {sorted(expected - previous.keys())}')
    return previous


def compare(stream, previous, targets):
    rows = {}
    changed = set()
    while header := stream.readline():
        style, seed, bars, seconds, notes, sets, autos, size = header.decode().rstrip('\n').split('\t')
        key = style, seed
        if key not in previous or key in rows:
            raise ValueError(f'unexpected or duplicate probe record: {key}')
        size = int(size)
        seconds = int(float(seconds))  # Whole seconds, as in the 1.22 archive.
        if min(size, seconds, int(bars)) <= 0 or min(int(notes), int(sets), int(autos)) < 0:
            raise ValueError(f'invalid probe header: {key}')
        payload = stream.read(size)
        if len(payload) != size:
            raise ValueError(f'truncated probe record: {key}')
        digest = hashlib.sha256(payload).hexdigest()
        if digest != previous[key]:
            changed.add(key)
        rows[key] = dict(style=style, seed=seed, bars=bars, seconds=seconds, notes=notes, sets=sets,
                         autos=autos, target=int(style in targets), changed=int(key in changed),
                         touch_sha256=previous[key], current_sha256=digest)
    if previous.keys() - rows.keys():
        raise ValueError(f'missing probe records: {sorted(previous.keys() - rows.keys())}')
    unexpected = sorted((k, s) for k, s in changed if k not in targets)
    if unexpected:
        raise ValueError(f'arrangements changed outside targets: {unexpected}')
    untouched = targets - {k for k, _ in changed}
    if untouched:
        raise ValueError(f'neither seed changed for targets: {sorted(untouched)}')
    return [rows[key] for key in previous]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--program', type=Path, required=True, help='compiled arrangement122.cpp')
    parser.add_argument('--targets', type=Path, required=True, help='whitespace-separated style IDs')
    parser.add_argument('--out', type=Path, required=True, help='TSV report')
    args = parser.parse_args()
    if args.out.resolve() in (REFERENCE, TRAITS, args.targets.resolve(), args.program.resolve()):
        parser.error('output must differ from the inputs')
    targets = set(args.targets.read_text().split())
    previous = baseline(targets)
    cmd = [args.program.resolve(), str(FIRST), str(COUNT)]
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as probe:
        rows = compare(probe.stdout, previous, targets)
        if probe.wait():
            raise subprocess.CalledProcessError(probe.returncode, cmd)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with NamedTemporaryFile(mode='w', dir=args.out.parent, delete=False) as f:
        writer = csv.DictWriter(f, fieldnames=rows[0].keys(), delimiter='\t', lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    Path(f.name).replace(args.out)
    rest = sum(not r['target'] for r in rows)
    changed = sum(r['changed'] for r in rows)
    print(f'{rest}/{rest} unchanged outside targets, {changed}/{len(rows) - rest} changed '
          f'across {len(targets)} targets, {len(rows)} arrangements checked')


if __name__ == '__main__':
    main()

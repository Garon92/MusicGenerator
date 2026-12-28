"""Compare the two new, disjoint pairs of full solo renders per target.

Lower values are closer to the reference. Only base/app and their two paired
components use calibration against typical real pairs. Axis deltas (app minus
base) and ranks use uncalibrated energy distance on all four songs. The seeds
are new, the held-out artists are the same as in 1.22. No audio is read here.
"""
import argparse
import json
import math
from pathlib import Path

from calibration import AXES, calibrated
from inputs import fileset
from measure import save
from references import LABELS, energy, evaluate, read_samples, table
from report import index


RELEASE = Path(__file__).resolve().parents[2] / 'docs/fidelity/122-release'
FIRST = 21600
CHECK = 27400
COUNT = 4


def renders(folder, targets, first):
    """Verify coverage and the exact whole-second durations used by audio.py."""
    seeds = [str(975731 + 7919 * i) for i in range(first, first + COUNT)]
    expected = {(k, s) for k in targets for s in seeds}
    ends = {}
    for r in table(folder / 'probe.tsv'):
        if r['style'] not in targets:
            continue
        key = r['style'], r['seed']
        start, duration = float(r['start']), float(r['seconds'])
        # sections.cpp prints nine significant digits, so allow rounding.
        if key not in expected or not math.isclose(start, ends.get(key, 0.), abs_tol=1e-5) or duration <= 0:
            raise ValueError(f'Unexpected seed or discontinuous score: {folder} {key}')
        ends[key] = start + duration
    if expected != ends.keys():
        raise ValueError(f'Missing scores in {folder}: {sorted(expected - ends.keys())}')
    records = {}
    for path in (folder / 'audio').glob('*.json'):
        item = json.loads(path.read_text())
        key = item['style'], str(item['seed'])
        if (key not in expected or key in records or path.stem != '-'.join(key)
                or int(ends[key]) != item['seconds']):
            raise ValueError(f'Unexpected render or duration: {path}')
        records[key] = item['features']
    if expected != records.keys():
        raise ValueError(f'Missing renders in {folder}: {sorted(expected - records.keys())}')
    return {k: [records[k, s] for s in seeds] for k in targets}


def references(ref):
    manifest = json.loads((RELEASE / 'calibration.json').read_text())
    if fileset(ref, [ref / name for name in ('acoustic.tsv', 'artists.tsv', 'counts.tsv')]) != \
            manifest['artifacts']['reference']:
        raise ValueError('Reference files differ from release 1.22')
    labels = index(LABELS)
    archived = index(RELEASE / 'calibration.tsv')
    # read_samples rejects reuse of artists, releases and recordings across
    # styles and between train/test. Fit the scale on training data only.
    samples = read_samples(ref, 'acoustic', set())
    convert, matrices, _, _ = evaluate(labels, 'acoustic', samples, True, omit_pulse=True)
    direct = {k: z for k, z in matrices['test'].items()
              if labels[k]['proxy'] not in ('both', 'recording')}
    if direct.keys() != {k for k, r in archived.items() if r['relative_new']}:
        raise ValueError('Different direct reference set from release 1.22')
    metadata = {}
    for k in direct:
        train, test = samples[k]['train'], samples[k]['test']
        if (len(train), len(test)) != (int(archived[k]['acoustic_train']), int(archived[k]['acoustic_test'])):
            raise ValueError(f'Reference count mismatch: {k}')
        metadata[k] = dict(test_artists=len(test), train_artists=len(train), direct_styles=len(direct),
                           audio_status=archived[k]['audio_status'], recording_tag=labels[k]['recording_tag'],
                           test_sources=';'.join(sorted({r['source'] for r in test})))
    return convert, matrices['train'], direct, metadata


def scores(style, train, direct, base, app):
    test = direct[style]
    first, second = [calibrated(train, test, base[i:i+2], app[i:i+2])[0] for i in (0, 2)]

    def rank(x):
        own = energy(x, test)
        return 1 + sum(int(energy(x, other) < own) for other in direct.values())

    deltas = {}
    for axis, dims in AXES.items():
        ref = test[:, dims]
        delta = energy(app[:, dims], ref) - energy(base[:, dims], ref)
        deltas['delta_' + axis] = round(float(delta), 7)
    return dict(style=style, base=round((first[0] + second[0]) / 2, 6),
                app=round((first[1] + second[1]) / 2, 6),
                first_base=first[0], first_app=first[1], second_base=second[0], second_app=second[1],
                rank_base=rank(base), rank_app=rank(app), **deltas)


def compare(root, targets, check=False):
    if not targets or len(set(targets)) != len(targets):
        raise ValueError('Expected a nonempty list of distinct target styles')
    convert, train, direct, metadata = references(root / 'ref')
    if missing := set(targets) - direct.keys():
        raise ValueError(f'Missing direct reference: {sorted(missing)}')
    first = CHECK if check else FIRST
    def load(name):
        folder = name + '-' + str(first) if check else 'independent-' + name
        return renders(root / folder, targets, first)
    base, app = load('base'), load('app')
    rows = []
    for k in targets:
        row = scores(k, train[k], direct, convert(base[k]), convert(app[k]))
        rows.append(dict(row, start=first, **metadata[k]))
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('--root', '--targets', '--out'):
        parser.add_argument(arg, type=Path, required=True)
    parser.add_argument("--check", action="store_true", help="use the final reserved block")
    args = parser.parse_args()
    rows = compare(args.root, args.targets.read_text().split(), args.check)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    save(args.out, rows)
    print(f'{len(rows)} styles, {COUNT} seeds each, '
          f'{sum(r["app"] < r["base"] for r in rows)} closer on average, '
          f'{sum(r["first_app"] < r["first_base"] and r["second_app"] < r["second_base"] for r in rows)} '
          'closer in both pairs')


if __name__ == '__main__':
    main()

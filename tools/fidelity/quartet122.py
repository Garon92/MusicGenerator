"""Exploratory four-way descriptor matching for the frozen 1.21 / 1.22-rc.1 pair.

Reads numbers only. Does not read votes or write to the listening or release checks.
"""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path

import numpy as np

from calibration import check_renders
from inputs import fileset
from measure import save
from references import (GROUPS, LABELS, energy_to_group, read_generated, read_samples,
                        transform)
from report import ROOT, index

DOC = ROOT / 'docs/fidelity/122'
PILOT = ROOT / 'docs/poslech/122/index.html'
SEEDS = [str(975731 + 7919 * i) for i in (410, 411)]
VERSIONS = ('reference', 'v121', 'rc1')


def load_pilot(path, labels):
    # Read the options actually presented by this pilot, not a future questionnaire.
    prefix = 'const data='
    data, = [json.loads(line[len(prefix):]) for line in path.read_text(encoding='utf-8').splitlines()
             if line.startswith(prefix)]
    choices = [item['choices'] for item in data['items']]
    if (set(data['names']) != set(labels) or
            any(len(q) != 4 or len(set(q)) != 4 or not set(q) <= set(labels) for q in choices) or
            Counter(q[0] for q in choices) != Counter(list(labels))):
        raise ValueError('Expected exactly one four-way question per target')
    return data['names'], Counter(tuple(sorted(q)) for q in choices)


def verify_inputs(root):
    # Verify the original frozen evidence, irrespective of the engine now in the tree.
    ref = root / 'ref'
    digests = dict(reference=fileset(ref, [ref / f for f in ('acoustic.tsv', 'artists.tsv', 'counts.tsv')]))
    for version, key in [('base', 'old'), ('rc', 'new')]:
        files = [root / (version + suffix) / f for suffix in ('', '-fresh')
                 for f in ('rank.tsv', 'songs.tsv', 'probe.tsv')]
        files.extend((root / (version + '-fresh') / 'audio').glob('*.json'))
        digests[key] = fileset(root, files)
    original = json.loads((DOC / 'calibration.json').read_text())['artifacts']
    if any(original[k] != digest for k, digest in digests.items()):
        raise ValueError('Input files differ from the 1.22.0-rc.1 calibration')
    digests['pilot_and_labels'] = fileset(ROOT, [PILOT, LABELS])
    return digests


def coverage(label, samples):
    if label['proxy'] in ('both', 'recording'):
        return 'proxy'
    if len(samples['train']) < 6 or len(samples['test']) < 4:
        return 'insufficient'
    return 'no_complete_quartet'


def load_data(root, labels):
    recordings = read_samples(root / 'ref', 'acoustic', set())
    status = {k: coverage(row, recordings.get(k, {'train': [], 'test': []}))
              for k, row in labels.items()}
    # Fit the 17-feature scale only to direct training artists. Membership
    # of the eligible set uses counts, never the test scores or generator.
    active = sorted(k for k in status if status[k] == 'no_complete_quartet')
    project = transform([r for k in active for r in recordings[k]['train']], GROUPS)
    train = {k: project(recordings[k]['train']) for k in active}
    sources = {'reference': {k: project(recordings[k]['test']) for k in active}}
    for folder, version in [('base-fresh', 'v121'), ('rc-fresh', 'rc1')]:
        check_renders(root / folder, labels)
        _, rows = read_generated(root / folder)
        sources[version] = {k: project([rows[k][s] for s in SEEDS]) for k in active}
    return status, train, sources


def predict(x, options, train):
    """Equal credit on ties. Do not privilege the published correct answer."""
    costs = np.column_stack([energy_to_group(x, train[k], False) for k in options])
    if not np.isfinite(costs).all() or len(costs) == 0:
        raise ValueError('Missing or non-finite observations')
    tied = np.isclose(costs, costs.min(axis=1, keepdims=True), rtol=1e-12, atol=1e-12)
    return tied / tied.sum(axis=1, keepdims=True)


def rates(means):
    r, a, b = map(float, means)
    return {k: round(v, 8) for k, v in zip(
        (*VERSIONS, 'rc1_minus_v121', 'rc1_minus_reference'), (r, a, b, b-a, b-r))}


def comparisons(groups, train, sources):
    # Each distinct set is one context. Rotate *all* four true labels
    # through it once, including styles that were originally only distractors.
    contexts, cells = [], []
    correct = defaultdict(lambda: defaultdict(list))
    for i, options in enumerate(sorted({tuple(sorted(q)) for q in groups}), 1):
        if len(options) != 4 or len(set(options)) != 4:
            raise ValueError('Four different labels required')
        q = f'Q{i:02}'
        diagonal = []
        for pos, k in enumerate(options):
            means = []
            for v in VERSIONS:
                weights = predict(sources[v][k], options, train)
                means.append(weights.mean(axis=0))
                correct[k][v].append(weights[:, pos])
            diagonal.append(np.array(means)[:, pos])
            for j, predicted in enumerate(options):
                cells.append(dict(quartet=q, target=k, predicted=predicted,
                                  **rates(np.array(means)[:, j])))
        contexts.append(dict(quartet=q, choices=' '.join(options), **rates(np.mean(diagonal, axis=0))))
    if not contexts:
        raise ValueError('No complete quartet')
    # Repeated use of a recording does not make it an independent observation.
    scores = {k: {v: np.mean(x, axis=0) for v, x in correct[k].items()} for k in sorted(correct)}
    return contexts, cells, scores


def summarize(scores, groups, equal_targets):
    # Equal weight per quartet keeps its four classes equally probable.
    # Equal weight per label is a useful sensitivity check, but lets a
    # guesser exploit the differing occurrence counts of the options.
    counts = Counter(k for q in groups for k in q)
    weights = np.array([1 if equal_targets else counts[k] for k in scores], dtype=float)
    weights /= weights.sum()
    share = {k: w / counts[k] for k, w in zip(scores, weights)}
    blind = sum(max(share[k] for k in q) for q in groups)
    means = np.array([[x[v].mean() for v in VERSIONS] for x in scores.values()])
    change = means[:, 2] - means[:, 1]
    # Resample test artists within each target, keeping every artist's
    # predictions together across contexts. Both training and labels stay fixed.
    rng = np.random.default_rng(122410)
    draws = np.zeros(5000)
    for w, x in zip(weights, scores.values()):
        ref = x['reference']
        draws += w * rng.choice(ref, size=(len(draws), len(ref))).mean(axis=1)
    # Two paired generator seeds cannot support a reliable interval.
    # Report their results separately, preserving the pairing across all labels.
    generated = np.array([[x[v] for v in VERSIONS[1:]] for x in scores.values()])
    if generated.shape != (len(scores), 2, len(SEEDS)):
        raise ValueError('Unpaired generator seeds')
    by_seed = {}
    for seed, (a, b) in zip(SEEDS, np.average(generated, axis=0, weights=weights).T):
        by_seed[seed] = dict(v121=round(float(a), 8), rc1=round(float(b), 8),
                             rc1_minus_v121=round(float(b-a), 8))
    return dict(best_using_options_only=round(float(blind), 8),
                **rates(np.average(means, axis=0, weights=weights)),
                reference_bootstrap_95=np.quantile(draws, [.025, .975]).round(8).tolist(),
                paired_by_seed=by_seed, higher=int(np.sum(change > 1e-12)),
                lower=int(np.sum(change < -1e-12)), unchanged=int(np.sum(np.abs(change) <= 1e-12)))


def main(root, out):
    artifacts = verify_inputs(root)
    labels = index(LABELS)
    names, pilot = load_pilot(PILOT, labels)
    status, train, sources = load_data(root, labels)
    eligible = [q for q in pilot if all(k in train for k in q)]
    contexts, cells, scores = comparisons(eligible, train, sources)
    targets = []
    for k in sorted(labels):
        if k in scores:
            status[k] = 'included'
        row = dict(style=k, name=names[k], status=status[k],
                   contexts=sum(k in q for q in eligible),
                   train=len(train[k]) if k in train else '',
                   test=len(sources['reference'][k]) if k in train else '')
        if k in scores:
            row.update(rates([scores[k][v].mean() for v in VERSIONS]))
        targets.append(row)
    summary = dict(exploratory_only=True, inputs=artifacts, coverage=Counter(status.values()),
                   pilot_questions=sum(pilot.values()), pilot_sets=len(pilot),
                   pilot_unique_targets=sum(n == 1 for n in pilot.values()),
                   eligible_questions=sum(pilot[q] for q in eligible), quartets=len(contexts),
                   targets=len(scores), artists=sum(len(x['reference']) for x in scores.values()),
                   songs_per_version=len(SEEDS)*len(scores), uniform_guess=.25,
                   by_quartet=summarize(scores, eligible, False),
                   by_target=summarize(scores, eligible, True))
    out.mkdir(parents=True, exist_ok=True)
    save(out / 'quartets.tsv', contexts)
    save(out / 'confusion.tsv', cells)
    columns = dict.fromkeys(k for row in targets for k in row)
    save(out / 'styles.tsv', [{**columns, **row} for row in targets])
    (out / 'summary.json').write_text(json.dumps(summary, indent=2, allow_nan=False) + '\n')
    print(json.dumps(summary, indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=ROOT / '.local/122')
    parser.add_argument('--out', type=Path, default=DOC / 'quartets')
    args = parser.parse_args()
    main(args.root, args.out)

"""Audit reference discrimination, paired render scores and tempo distributions.

No access to the Internet or external audio. Without --final the held-out
observations are excluded from all calculations, including the scale.
"""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import numpy as np
from references_fetch import LABELS, canonical, save, table
from references_artists import FIELDS
from inputs import inputs

# Five equally weighted groups. The tempo circle has one coordinate's weight.
GROUPS = (
    ('centroid', 'rolloff', 'entropy', 'complexity'),
    ('low', 'middle_low', 'middle_high', 'high'),
    ('onsets', 'pulse', 'tempo'),
    ('dynamics',),
    ('pitch', 'dissonance', 'chordStrength', 'chordRate', 'hpcp'),
)
AUDIO = [key for group in GROUPS for key in group]


def columns(rows, keys):
    result = np.asarray([[float(r[k]) for k in keys] for r in rows], dtype=float)
    if not np.all(np.isfinite(result)) or np.any(result[:, keys.index('tempo')] <= 0):
        raise ValueError('Malformed reference or rendered data')
    return result


def distance(a, b):
    return np.linalg.norm(a[:, None, :] - b[None, :, :], axis=2)


def energy(a, b):
    return max(0., 2 * distance(a, b).mean() - distance(a, a).mean() - distance(b, b).mean())


def tempo_gap(a, b):
    """Circular W1 on log2 BPM, expressed as a multiplicative percentage."""
    x = np.sort(np.log2(a) % 1)
    y = np.sort(np.log2(b) % 1)
    z = np.unique(np.r_[0., x, y, 1.])
    w = np.diff(z)
    diff = np.searchsorted(x, z[:-1], 'right')/len(x) - np.searchsorted(y, z[:-1], 'right')/len(y)
    order = np.argsort(diff)
    median = diff[order[np.searchsorted(np.cumsum(w[order]), .5)]]
    return 100 * (2**np.sum(w * np.abs(diff-median)) - 1)


def transform(rows, groups):
    """Fit robust reference scales using training observations only."""
    keys = [k for g in groups for k in g]
    amplitudes = np.array([1 / np.sqrt(len(groups) * len(g)) for g in groups for _ in g])
    lo, center, hi = np.quantile(columns(rows, keys), [.25, .5, .75], axis=0)
    scale = (hi-lo) / 1.349
    scale[scale < 1e-8] = 1.
    tempo = keys.index('tempo')

    def convert(current):
        raw = columns(current, keys)
        phase = 2*np.pi*np.log2(raw[:, tempo])
        standardized = np.clip((raw-center) / scale, -5., 5.)
        standardized[:, tempo] = np.sin(phase)
        return np.c_[standardized*amplitudes, np.cos(phase)*amplitudes[tempo]]
    return convert


def energy_to_group(matrix, train, exclude_self):
    # Energy distance of each point mass from the training group.
    cross = distance(matrix, train)
    within = distance(train, train)
    n = len(train)
    if exclude_self:
        # Remove that row and column, including the diagonal.
        return 2*cross.sum(axis=1)/(n-1) - (within.sum() - 2*within.sum(axis=1))/(n-1)**2
    return 2*cross.mean(axis=1) - within.mean()


def accuracy(label, rival, train, samples, development):
    def one(first, second):
        a = energy_to_group(samples[first], train[first], development)
        b = energy_to_group(samples[first], train[second], False)
        return .5 + .5 * np.mean(np.sign(b-a))
    return (one(label, rival) + one(rival, label)) / 2


def family_neighbours(mapping, train):
    centers = {k: matrix.mean(axis=0) for k, matrix in train.items()}
    for k in train:
        family = [j for j in train if j != k and mapping[j]['family'] == mapping[k]['family']]
        if family:
            yield k, sorted(family, key=lambda j: np.linalg.norm(centers[k]-centers[j]))[:3]


def stable_acoustic(rows):
    # MusicRhythmDescriptors.cpp in Essentia 36ec3d92 maps spread and
    # weight to the same output field. Older archived scalar-only rows
    # cannot be reliably repaired. Drop that column on BOTH sides before
    # fitting scales and rebalance the two remaining rhythm features.
    if GROUPS[2] != ('onsets','pulse','tempo') or AUDIO[9]!='pulse':
        raise ValueError('Update stable acoustic projection for new schema')
    groups = tuple(tuple(k for k in g if k!='pulse') for g in GROUPS)
    convert = transform(rows,groups)
    # Keep AXES addresses, including the second tempo coordinate, stable.
    # No pulse value is read. The constant coordinate contributes zero.
    return lambda current: np.insert(convert(current),9,0.,axis=1)


def evaluate(mapping, source, data, final, *, omit_pulse=False):
    # Only training data determine which styles are separable. The list is
    # frozen before doing any comparison with output from the generator.
    splits = ['train', 'test'] if final else ['train']
    groups = GROUPS if source == 'acoustic' else (FIELDS,)
    active = {s: part for s, part in data.items() if len(part['train']) >= 6 and len(part['test']) >= 4}
    fit = [r for part in active.values() for r in part['train']]
    if omit_pulse and source!='acoustic':
        raise ValueError('Expected acoustic inputs')
    project = stable_acoustic(fit) if omit_pulse else transform(fit, groups)
    matrices = {fold: {s: project(part[fold]) for s, part in active.items()} for fold in splits}
    train = matrices['train']
    rivals = dict(family_neighbours(mapping, train))
    rates, details = {}, []
    for fold, matrix in matrices.items():
        rates[fold] = {}
        for label, alternatives in rivals.items():
            vals = []
            for other in alternatives:
                acc = accuracy(label, other, train, matrix, fold == 'train')
                vals.append(acc)
                details.append(dict(source=source, split=fold, style=label, neighbor=other,
                                    n=len(matrix[label]), n_other=len(matrix[other]), balanced=round(acc, 7)))
            rates[fold][label] = float(np.mean(vals))
    return project, matrices, rates, details


def control(mapping, source, train, test, allowed, draws=999):
    # Permute within families, preserving group sizes and the actual overlap
    # of the three neighbour comparisons. All predictions are fixed in advance.
    rng = np.random.default_rng(21638)
    rivals = dict(family_neighbours(mapping, train))
    results = []
    for fam in sorted({mapping[s]['family'] for s in rivals}):
        ids = sorted(s for s in rivals if mapping[s]['family'] == fam)
        vectors = np.concatenate([test[s] for s in ids])
        cost = {s: energy_to_group(vectors, train[s], False) for s in ids}
        indices = np.arange(len(vectors))
        assignments = np.vstack([indices, *[rng.permutation(indices) for _ in range(draws)]])
        parts, j = {}, 0
        for s in ids:
            parts[s] = assignments[:, j:j+len(test[s])]
            j += len(test[s])
        for a in ids:
            if a not in allowed:
                continue
            votes = []
            for b in rivals[a]:
                win = .5 + .5*np.sign(cost[b]-cost[a])
                votes.append(.5*(win[parts[a]].mean(axis=1) + 1 - win[parts[b]].mean(axis=1)))
            results.append(np.mean(votes, axis=0))
    if not results:
        raise ValueError(f'No eligible comparisons for {source}')
    score = np.mean(results, axis=0)
    return dict(source=source, styles=len(results), balanced=float(score[0]),
                shuffled=float(score[1:].mean()), chance=0.5, shuffles=draws,
                p=float((1+np.count_nonzero(score[1:] >= score[0]))/(1+draws)))


def read_samples(root, source, used):
    groups = defaultdict(lambda: {'train': [], 'test': []})
    for row in table(root / ('acoustic.tsv' if source == 'acoustic' else 'artists.tsv')):
        keys = {canonical(row['artist'])}
        if source == 'acoustic':
            keys.update([row['recording_mbid'], row['release_mbid'], *row['artist_mbid'].split(';')])
        else:
            keys.update([row['id'], row['pulse_track']])
        if used.intersection(keys):
            raise ValueError(f'Duplicate reference identity: {row["style"]}')
        used.update(keys)
        groups[row['style']][row['split']].append(row)
    return groups


def read_generated(folder):
    duration = defaultdict(lambda: defaultdict(float))
    beats = defaultdict(lambda: defaultdict(float))
    path = folder / 'probe.tsv'
    if path.exists():
        for r in table(path):
            k, seed, t = r['style'], r['seed'], float(r['seconds'])
            duration[k][seed] += t
            beats[k][seed] += t*float(r['bpm'])
    bpm = {k: {s: x/duration[k][s] for s, x in vals.items()} for k, vals in beats.items()}
    audio = defaultdict(dict)
    for path in sorted((folder / 'audio').glob('*.json')):
        item = json.loads(path.read_text())
        k, seed = item['style'], str(item['seed'])
        if seed in audio[k]:
            raise ValueError(f'Duplicate render {k} {seed}')
        audio[k][seed] = item['features']
    return bpm, audio


def reference_profile(source, mapping, data, rates):
    keys = AUDIO if source == 'acoustic' else FIELDS
    kind = 'proxy' if mapping['proxy'] in ('both', 'recording' if source == 'acoustic' else 'artist') else 'direct'
    summary = np.quantile(columns(data['train'], keys), [.1, .5, .9], axis=0)
    return dict(source=source, kind=kind, n=len(data['train'])+len(data['test']),
                train=len(data['train']), test=len(data['test']),
                features=dict(zip(keys, np.round(summary.T, 6).tolist())),
                accuracy=round(rates['train'].get(mapping['style'], 0), 5))


def paired(style, split, profile, samples, baselines, candidates, project=None):
    old = baselines.get(style, {})
    new = candidates.get(style, {})
    paired_seeds = sorted(set(old) & set(new))
    seeds = paired_seeds or sorted(old)
    usable = profile['kind'] == 'direct' and profile['n'] >= 10
    reason = 'ok' if usable else 'proxy' if profile['kind'] == 'proxy' else 'few_references'
    if project and usable and profile['accuracy'] < .6:
        usable, reason = False, 'weak_separation'
    if project and profile['source'] != 'acoustic':
        usable, reason = False, 'incompatible_descriptors'
    if not seeds:
        usable, reason = False, 'missing_baseline'
    if new and set(old) != set(new):
        usable, reason = False, 'incomplete_pairs'

    def score(data):
        if not seeds or (project and profile['source'] != 'acoustic'):
            return ''
        values = [data[k] for k in seeds]
        if project:
            return round(float(100/(1 + energy(project(values), project(samples)))), 6)
        return round(float(tempo_gap(values, [float(r['tempo']) for r in samples])), 6)
    before = score(old)
    after = score(new) if paired_seeds else ''
    delta = round(after-before, 6) if before != '' and after != '' else ''
    return dict(style=style, source=profile['source'], kind=profile['kind'], n=len(samples),
                split=split, pairs=len(paired_seeds), baseline=before, candidate=after, delta=delta,
                usable=int(usable), reason=reason)


def residuals(style, profile, baseline, candidate):
    # Avoid per-recording values in public reports. Show drift relative to
    # development references only, independent of the metric's eligibility.
    old, new = baseline[style], candidate[style]
    seeds = sorted(set(old) & set(new)) or sorted(old)
    if not seeds:
        return
    for key in AUDIO:
        lo, median, hi = profile['features'][key]
        before = float(np.median([old[s][key] for s in seeds]))
        after = float(np.median([new[s][key] for s in seeds])) if set(seeds) <= new.keys() else None
        yield dict(style=style, kind=profile['kind'], key=key, lower=lo, median=median, upper=hi,
                   generated=round(before, 6), candidate='' if after is None else round(after, 6))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--ref', type=Path, default=Path('.local/121/ref'))
    parser.add_argument('--base', type=Path, default=Path('.local/121/base'))
    parser.add_argument('--after', type=Path, default=Path('.local/121/after'))
    parser.add_argument('--final', action='store_true', help='Evaluate frozen candidate once on independent artists')
    args = parser.parse_args()
    mapping = {row['style']: row for row in table(LABELS)}
    bpm0, audio0 = read_generated(args.base)
    bpm1, audio1 = read_generated(args.after)
    if args.final:
        for style in mapping:
            if (len(bpm0.get(style, {})) != 100 or set(bpm0[style]) != set(bpm1.get(style, {}))
                or len(audio0[style]) < 2 or set(audio0[style]) != set(audio1[style])
                or not set(audio0[style]).issubset(bpm0[style])):
                raise ValueError(f'Unpaired or incomplete input for final comparison: {style}')
    used, profiles, values = set(), defaultdict(dict), {}
    details, tests = [], []
    for source in ('acoustic', 'artist'):
        groups = read_samples(args.ref, source, used)
        values[source] = groups
        convert, matrices, rates, results = evaluate(mapping, source, groups, args.final)
        if source == 'acoustic':
            projector = convert
        details.extend(results)
        for key, group in groups.items():
            profiles[key][source] = reference_profile(source, mapping[key], group, rates)
        eligible = {s for s in matrices['train'] if profiles[s][source]['kind'] == 'direct'
                    and rates['train'].get(s, 0) >= .6}
        print(f'{source}: {len(groups)} labels, {len(matrices["train"])} with enough references, {len(eligible)} eligible')
        if args.final:
            for ids, name in [(set(matrices['train']), 'all'), (eligible, 'eligible')]:
                tests.append(control(mapping, source + '_' + name, matrices['train'], matrices['test'], ids))
    if args.final:
        print(json.dumps(tests, indent=1))
        (args.ref/'holdout.json').write_text(json.dumps(tests, indent=1)+'\n')

    comparisons, tempos, differences, main_profiles = [], [], [], {}
    for key in mapping:
        def priority(source):
            p = profiles[key][source]
            return (p['n'] >= 10, p['kind'] == 'direct', source == 'acoustic', p['n'])
        if not profiles[key]:
            raise ValueError(f'No reference data for {key}')
        if 'acoustic' in profiles[key]:
            differences.extend(residuals(key, profiles[key]['acoustic'], audio0, audio1))
        primary = max(profiles[key], key=priority)
        main_profiles[key] = profiles[key][primary]
        for fold in (('train', 'test') if args.final else ('train',)):
            p = profiles[key].get('acoustic', main_profiles[key])
            comparisons.append(paired(key, fold, p, values[p['source']][key][fold], audio0, audio1, projector))
            # Use artist medians when present for broader coverage; prefer direct labels.
            artist = profiles[key].get('artist')
            p = artist if artist and artist['n'] >= 10 and artist['kind'] == 'direct' else main_profiles[key]
            tempos.append(paired(key, fold, p, values[p['source']][key][fold], bpm0, bpm1))
    if differences:
        save(args.ref/'differences.tsv', differences[0], differences)
    for name, rows in [('comparison', comparisons), ('bpm', tempos), ('validation', details)]:
        save(args.ref/(name+'.tsv'), rows[0], rows)
    for name, data in [('profiles', main_profiles), ('sources', profiles)]:
        (args.ref/(name+'.json')).write_text(json.dumps(data, indent=1)+'\n')
    if args.final:
        (args.ref/'inputs.json').write_text(json.dumps(inputs(args.base, args.after, args.ref), indent=2)+'\n')


if __name__ == '__main__':
    main()

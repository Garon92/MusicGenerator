"""Sensitivity checks on section summaries, not simulated audio or human judgements."""
import argparse
from collections import Counter, defaultdict
from itertools import groupby
from pathlib import Path
from statistics import mean

if __package__:
    from . import measure
else:
    import measure


def interventions(rows, rule):
    # Isolate one input of the diagnostic. An edited summary is not a playable score.
    if rule['lead'] == 'sparse' and any(r['section'] == 'k' for r in rows):
        yield 'fill_break', 'focus', [
            dict(r, lead=r['bars']) if r['section'] == 'k' else r for r in rows]
    if rule['pad'] in ('avoid', 'bed'):
        yield 'pad_' + rule['pad'], 'clean', [
            dict(r, pad=r['bars'], leadPad=r['lead']) for r in rows]
    if rule['groove'] == 'broken':
        yield 'force_floor', 'groove', [
            dict(r, floor=r['bars'], offkick=0, drumBars=r['bars']) for r in rows]
    if rule['groove'] == 'floor':
        yield 'remove_floor', 'groove', [dict(r, floor=0) for r in rows]
    if rule['arc'] in ('chorus', 'build'):
        body = [r for r in rows if r['section'] not in 'ioe'] or rows
        n = sum(int(r['bars']) for r in body)
        weight = sum(float(r['weight']) for r in body) / n
        voices = sum(int(r['voices']) for r in body) / n
        yield 'flat_activity', 'shape', [
            dict(r, weight=weight * int(r['bars']), voices=voices * int(r['bars'])) for r in rows]
    # The current summary deliberately ignores BPM. Chronology is a distinct blind spot.
    yield 'tempo_x2', 'core', [dict(r, bpm=2 * float(r['bpm'])) for r in rows]
    yield 'reverse_sections', 'shape', list(reversed(rows))


def catalogue():
    rules = list(measure.read(Path(__file__).with_name('traits.tsv')))
    styles = {r['style']: r for r in rules}
    if len(rules) != 150 or len(styles) != 150:
        raise ValueError('Expected exactly 150 individual style IDs')
    for key in ('core', 'development', 'avoid', 'contrast', 'probe', 'metric'):
        if len({r[key].strip() for r in rules if r[key].strip()}) != len(styles):
            raise ValueError(f'Missing or repeated profile text in {key}')
    categories = {
        'scope': {'groove', 'arrangement', 'timbre', 'context'},
        'lead': {'sparse', 'motif', 'song', 'solo'},
        'groove': {'none', 'pulse', 'broken', 'floor', 'backbeat', 'other'},
        'arc': {'build', 'chorus', 'soloist', 'continuous', 'movement'},
        'pad': {'avoid', 'possible', 'bed'},
    }
    for style, r in styles.items():
        if r['neighbor'] == style or r['neighbor'] not in styles:
            raise ValueError(f'Invalid comparison for {style}')
        for k, allowed in categories.items():
            if r[k] not in allowed:
                raise ValueError(f'Unknown {k} for {style}')
    return styles


def barycentre(rows):
    """Position of symbolic activity within the body, measured in bars from its midpoint."""
    body = [r for r in rows if r['section'] not in 'ioe'] or rows
    mass = moment = bars = 0.
    for r in body:
        width, weight = int(r['bars']), float(r['weight'])
        moment += (bars + width / 2) * weight
        mass += weight
        bars += width
    if mass <= 0 or bars <= 0:
        raise ValueError('Missing musical activity')
    return moment / (mass * bars) - .5


def check(path, rules, count):
    results = defaultdict(list)
    position = defaultdict(list)
    seeds = defaultdict(set)
    for (style, seed), group in groupby(measure.read(path), key=lambda r: (r['style'], int(r['seed']))):
        if seed in seeds[style]:
            raise ValueError(f'Duplicate song {style}, {seed}')
        seeds[style].add(seed)
        rule, rows = rules[style], list(group)
        original = measure.one(rows, rule)
        centre = barycentre(rows)
        if abs(centre + barycentre(rows[::-1])) > 1e-8:
            raise ValueError(f'Unexpected activity after time reversal in {style}, {seed}')
        position[style].append(centre)
        for test, field, altered in interventions(rows, rule):
            delta = measure.one(altered, rule)[field] - original[field]
            results[test, field, style].append(0. if abs(delta) < 1e-8 else delta)
    if set(seeds) != set(rules) or any(len(s) != count for s in seeds.values()) or len(set(map(frozenset, seeds.values()))) != 1:
        raise ValueError(f'Expected the same {count} seeds per style')
    return seeds, results, position


def tabulate(edition, results):
    for (test, field, style), deltas in sorted(results.items()):
        yield dict(edition=edition, test=test, field=field, style=style, songs=len(deltas),
                   worse=sum(x < 0 for x in deltas), same=deltas.count(0.), better=sum(x > 0 for x in deltas),
                   points=round(100 * mean(deltas), 5))


def summarize(rows):
    for (edition, test, field), group in groupby(rows, key=lambda r: (r['edition'], r['test'], r['field'])):
        styles = list(group)
        totals = Counter()
        for row in styles:
            totals.update({k: row[k] for k in ('songs', 'worse', 'same', 'better')})
        yield dict(edition=edition, test=test, field=field, styles=len(styles), **totals,
                   points=round(mean(r['points'] for r in styles), 3))


def order_table(edition, position, rules):
    for arc in sorted({r['arc'] for r in rules.values()}):
        songs = [x for style, values in position.items() if rules[style]['arc'] == arc for x in values]
        yield dict(edition=edition, arc=arc, songs=len(songs), later=sum(x > 1e-8 for x in songs),
                   earlier=sum(x < -1e-8 for x in songs), offset_percent=round(100 * mean(songs), 3))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('old', type=Path, help='Baseline probe.tsv')
    parser.add_argument('new', type=Path, help='Candidate probe.tsv')
    parser.add_argument('out', type=Path)
    parser.add_argument('--count', type=int, default=100)
    args = parser.parse_args()
    rules = catalogue()
    old_seeds, old, old_position = check(args.old, rules, args.count)
    new_seeds, new, new_position = check(args.new, rules, args.count)
    if old_seeds != new_seeds:
        raise ValueError('Cannot compare unmatched samples')
    rows = [*tabulate('old', old), *tabulate('new', new)]
    summary = list(summarize(rows))
    args.out.mkdir(exist_ok=True, parents=True)
    measure.save(args.out / 'controls-by-style.tsv', rows)
    measure.save(args.out / 'controls.tsv', summary)
    measure.save(args.out / 'order.tsv', [*order_table('old', old_position, rules), *order_table('new', new_position, rules)])
    for r in summary:
        if r['test'] in ('pad_bed', 'tempo_x2'):
            if r['worse'] or r['better']:
                raise ValueError(f"Unintended penalty or bonus in {r['test']}")
        elif r['test'] != 'reverse_sections' and (not r['worse'] or r['better']):
            raise ValueError(f"Check intervention direction in {r['test']}")
    print((args.out / 'controls.tsv').read_text(encoding='utf-8'), end='')

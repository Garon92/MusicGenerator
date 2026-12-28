"""Offline diagnostic on panel/groups.txt. No votes, audio, scoring or release decisions."""
import argparse
from collections import Counter
from fractions import Fraction
from itertools import combinations
import json
from math import comb
from pathlib import Path

import numpy as np
import quartet122 as q
from report import TRAITS, index

TOOLS = TRAITS.parent
NAMES = ('reference', 'v121', 'candidate')
# In Essentia 36ec3d92, MusicRhythmDescriptors.cpp writes firstPeakWeight
# and firstPeakSpread to the same entry. Exclude it from both populations
# before scaling so references.transform divides each group's weight anew.
GROUPS = tuple(tuple(k for k in g if k != 'pulse') for g in q.GROUPS)
if tuple(map(len, GROUPS)) != (4, 4, 2, 1, 5) or GROUPS[2] != ('onsets', 'tempo'):
    raise ValueError('Unexpected acoustic descriptor groups')
FEATURES = dict(count=sum(map(len, GROUPS)), groups=GROUPS, excluded=['pulse'],
                weight_per_group=1/len(GROUPS), fitted_on='direct_training_artists')


def check_inputs(root, version, measurements):
    """Check only the frozen evidence consumed here, independent of today's engine."""
    if Path(version).name != version or version in ('', '.', '..', 'base'):
        raise ValueError('Expected candidate folder name')
    ref = root / 'ref'
    hashes = dict(reference=q.fileset(ref, [ref / f for f in ('acoustic.tsv', 'artists.tsv', 'counts.tsv')]))
    for folder, key in [('base', 'old'), (version, 'new')]:
        files = [root / (folder + suffix) / f for suffix in ('', '-fresh')
                 for f in ('rank.tsv', 'songs.tsv', 'probe.tsv')]
        hashes[key] = q.fileset(root, [*files, *(root / (folder + '-fresh') / 'audio').glob('*.json')])
    manifest = json.loads((measurements / 'calibration.json').read_text())['artifacts']
    if any(manifest[k] != v for k, v in hashes.items()):
        raise ValueError('Inputs differ from frozen calibration')
    hashes['calibration'] = q.fileset(measurements, [measurements / f'calibration.{x}' for x in ('tsv', 'json')])
    hashes['design'] = q.fileset(TOOLS, [TRAITS, q.LABELS, TOOLS / 'panel/groups.txt',
                                        TOOLS / 'panel/template.html', TOOLS / 'quartet122.py',
                                        TOOLS / 'references.py'])
    hashes['analysis'] = q.fileset(Path(__file__).parent, [Path(__file__)])
    return hashes


def load_data(root, version, labels):
    # Same training-only procedure and 6/4 eligibility, omitting pulse for every source.
    samples = q.read_samples(root / 'ref', 'acoustic', set())
    status = {k: q.coverage(labels[k], samples[k]) for k in labels}
    active = sorted(k for k in labels if status[k] == 'no_complete_quartet')
    project = q.transform([r for k in active for r in samples[k]['train']], GROUPS)
    train = {k: project(samples[k]['train']) for k in active}
    sources = {q.VERSIONS[0]: {k: project(samples[k]['test']) for k in active}}
    # quartet122 calls its third slot 'rc1'. It always holds the requested candidate here.
    for folder, slot in zip(('base', version), q.VERSIONS[1:]):
        fresh = root / (folder + '-fresh')
        q.check_renders(fresh, labels)
        _, audio = q.read_generated(fresh)
        sources[slot] = {k: project([audio[k][s] for s in q.SEEDS]) for k in active}
    return samples, status, train, sources


def design(pools, neighbor):
    """One equally probable pool per question, then four draws without replacement."""
    if not pools or any(not 4 <= len(p) <= 6 for p in pools) or (
            sorted(k for p in pools for k in p) != sorted(neighbor)):
        raise ValueError('Expected disjoint 4–6 style pools covering the catalogue')
    if any(n not in neighbor or n == k for k, n in neighbor.items()):
        raise ValueError('Invalid neighbour')
    owners = {k: i for i, p in enumerate(pools, 1) for k in p}
    mass = {c: Fraction(1, len(pools) * comb(len(p), 4))
            for p in pools for c in combinations(sorted(p), 4)}
    return owners, mass


def incidence(mass, neighbor):
    # Each quartet has four equally likely targets, even after filtering complete sets.
    total = sum(mass.values(), Fraction())
    count, near, weights = Counter(), Counter(), Counter()
    seen = Fraction()
    for c, w in mass.items():
        for k in c:
            count[k] += 1
            weights[k] += w / 4
            if neighbor[k] in c:
                near[k] += 1
                seen += w / 4
    stats = dict(sets=len(mass), targets=len(count), target_cases=4*len(mass),
                 draw_probability=str(total), probability=float(total),
                 neighbor_possible=len(near), neighbor_target_cases=sum(near.values()),
                 p_neighbor_given_set_eligible=str(seen / total) if total else None,
                 p_neighbor=float(seen / total) if total else None)
    return stats, count, near, weights


def numbers(values):
    return {name: round(float(value), 8) for name, value in zip(NAMES, values)}


def assess(mass, neighbor, train, sources):
    stats, _, _, weights = incidence(mass, neighbor)
    if not mass:
        return stats, {}, [], {}
    rows, cells, scores = q.comparisons(mass, train, sources)
    # A target belongs to exactly one pool. All sets containing it thus have
    # identical unconditioned mass, so quartet122's within-target mean is exact.
    w = np.array([float(weights[k]) for k in scores])
    means = np.array([[x[v].mean() for v in q.VERSIONS] for x in scores.values()])
    avg = np.average(means, axis=0, weights=w)
    paired = np.array([[x[v] for v in q.VERSIONS[1:]] for x in scores.values()])
    if paired.shape != (len(scores), 2, len(q.SEEDS)):
        raise ValueError('Unpaired generator seeds')
    by_seed = {}
    for seed, (a, b) in zip(q.SEEDS, np.average(paired, axis=0, weights=w).T):
        by_seed[seed] = dict(v121=round(float(a), 8), candidate=round(float(b), 8),
                             candidate_minus_v121=round(float(b - a), 8))
    stats.update(classifier=numbers(avg), candidate_minus_v121=round(float(avg[2] - avg[1]), 8),
                 artists=sum(len(x[q.VERSIONS[0]]) for x in scores.values()),
                 songs_per_version=len(q.SEEDS)*len(scores), by_seed=by_seed)
    sets = {tuple(r['choices'].split()): dict(quartet=r['quartet'], **numbers(r[v] for v in q.VERSIONS))
            for r in rows}
    confusion = [dict(quartet=r['quartet'], target=r['target'], predicted=r['predicted'],
                      **numbers(r[v] for v in q.VERSIONS)) for r in cells]
    labels = {k: numbers(row) for k, row in zip(scores, means)}
    return stats, sets, confusion, labels


def overview(out, summary, groups, styles):
    all_sets, measured, selected = (summary[k] for k in ('all', 'complete', 'selected_only'))
    def pct(x):
        return f'{100*x:.2f}'.replace('.', ',')+' %'
    def delta(x):
        return f'{100*x:+.2f}'.replace('.', ',')
    unavailable = ', '.join(r['name'] for r in styles if not r['neighbor_sets'])
    with_data = sum(g['eligible'] > 0 for g in groups)
    lines = [
        '# Rozlišitelnost profilů při losování čtyř odpovědí', '',
        '**Průzkumná kontrola.** Algoritmus vybírá podle číselných charakteristik skladeb. '
        'Výpočet nečte hlasy posluchačů, nezjišťuje lidskou rozpoznatelnost a nemění hudební skóre ani podmínky vydání.', '',
        f'Přímá data má v potřebném počtu {summary["direct"]} ze {summary["catalogue"]} stylů. '
        f'Úplná čtveřice existuje pro **{measured["targets"]} stylů ve {with_data} z {len(groups)} skupin**. '
        f'Ze {all_sets["sets"]} možných nabídek jich můžeme posoudit {measured["sets"]}. '
        f'Při skutečném losování jde o **{pct(measured["probability"])} otázek** '
        f'({measured["draw_probability"]}). O zbývajících otázkách tento odhad nic neříká.', '',
        '| Výběr | Čtveřic | Stylů | Kontrolní interpreti | 1.21 | Kandidát | Změna v p. b. |',
        '|---|---:|---:|---:|---:|---:|---:|']
    results = ' | '.join(pct(measured['classifier'][k]) for k in NAMES)
    lines += [f'| Přímá data | {measured["sets"]} | {measured["targets"]} | {results} | '
              f'{delta(measured["candidate_minus_v121"])} |', '',
              f'Hlavní srovnání zahrnuje {measured["artists"]} kontrolních interpretů a '
              f'{measured["songs_per_version"]} skladeb na verzi. '
              'Pro každou úplnou nabídku mají čtyři cíle stejnou pravděpodobnost. Samotné názvy tedy umožní v průměru 25 % zásahů. '
              'Původní příznak výběru stylů `selected` zde nepoužíváme.', '',
              '| Zadání | 1.21 | Kandidát | Změna v p. b. |', '|---|---:|---:|---:|']
    for seed, row in measured['by_seed'].items():
        lines.append(f'| {seed} | {pct(row["v121"])} | {pct(row["candidate"])} | {delta(row["candidate_minus_v121"])} |')
    lines += ['', '## Sousední styl z katalogu', '',
              f'Žánr uvedený ve sloupci `neighbor` v `traits.tsv` může být v nabídce u {all_sets["neighbor_possible"]} '
              f'ze {summary["catalogue"]} cílů. Figuruje v {all_sets["neighbor_target_cases"]} z {all_sets["target_cases"]} '
              f'kombinací nabídky a cíle. Po zohlednění losování ho obsahuje {pct(all_sets["p_neighbor"])} otázek. '
              f'Mezi úplnými nabídkami je dostupný u {measured["neighbor_possible"]} z {measured["targets"]} cílů '
              f'({pct(measured["p_neighbor"])} vyhodnotitelných otázek).', '',
              'Mezi styly, jejichž soused je v jiné skupině, patří '+unavailable+'.', '',
              '## Výpočet', '',
              'Každá skupina přispívá jednou otázkou. Ve skupině o čtyřech, pěti nebo šesti stylech '
              'se losuje z jedné, pěti nebo patnácti čtveřic. Proto se jejich váhy liší. '
              'Po omezení na úplné nabídky dělíme původní váhu jejich součtem. Uvnitř nabídky průměrujeme '
              'přes čtyři možné cíle. Každý interpret i každé zadání mají v rámci daného cíle stejnou váhu.', '',
              'Používáme přímé profily AcousticBrainz s nejméně šesti trénovacími a čtyřmi kontrolními interprety. '
              f'**Počítáme s {summary["features"]["count"]} charakteristikami.** '
              'Z profilů interpretů i obou verzí generátoru jsme před výpočtem vyřadili `pulse`. '
              'Knihovna Essentia (36ec3d92) ukládá u prvního vrcholu rytmického histogramu jeho váhu a šířku '
              'do stejné položky. Hodnoty proto nelze spolehlivě porovnat. '
              'Měřítka vycházejí pouze z trénovacích interpretů. Pět skupin má po 20 % váhy. '
              'V rytmické skupině mají tempo a četnost nástupů po 10 %. Dvě souřadnice kruhového tempa se dělí o váhu jediné charakteristiky.', '',
              'Algoritmus vybere nejnižší energetickou vzdálenost, při shodě rozdělí bod. '
              'Nabídky se opakují nad stejnými interpretacemi, nevytvářejí další nezávislé skladby. '
              'Dvě zadání a deskriptory celých skladeb nestačí k závěru o rozpoznání krátkých úryvků.', '',
              '## Doplňková kontrola podle původního výběru stylů', '',
              f'Původní kalibrace se 17 charakteristikami označila {summary["selected_count"]} stylů jako `selected`. '
              'Tento starší výběr jsme nepřepočítali. Používáme ho pouze pro kontrolu citlivosti. '
              f'Po omezení na čtveřice složené výhradně z těchto stylů zbývá {selected["sets"]} nabídek '
              f'pro {selected["targets"]} stylů, '
              f'což odpovídá {pct(selected["probability"])} otázek.']
    if selected['sets']:
        rates = selected['classifier']
        lines += ['', f'I zde počítáme se 16 charakteristikami bez `pulse`. '
                  f'Výsledek u kontrolních interpretů je {pct(rates["reference"])}, '
                  f'u 1.21 {pct(rates["v121"])} a u kandidáta {pct(rates["candidate"])}.']
    lines += ['',
              '[Skupiny](groups.tsv) · [Všech 150 stylů](styles.tsv) · [Nabídky](quartets.tsv) · '
              '[Záměny](confusion.tsv) · [Výsledky a otisky](summary.json)', '']
    (out / 'overview.md').write_text('\n'.join(lines), encoding='utf-8')


def run(root, version, measurements, out):
    # Only the historical selected-only sensitivity subset uses a
    # 17-feature label. Classification itself always uses the 16 inputs.
    meta=json.loads((measurements/'calibration.json').read_text())
    if meta.get('profile')=='comparable16':
        measurements=measurements/'legacy17'
        legacy=json.loads((measurements/'calibration.json').read_text())
        if legacy.get('profile')!='legacy17' or legacy['artifacts']!=meta['artifacts']:
            raise ValueError('Different source data for the legacy selection')
    hashes = check_inputs(root, version, measurements)
    labels, traits = index(q.LABELS), index(TRAITS)
    calibrated = index(measurements / 'calibration.tsv')
    pools = [line.split() for line in (TOOLS / 'panel/groups.txt').read_text().splitlines() if line.strip()]
    if len(pools) != 29 or len(traits) != 150 or set(labels) != set(traits) or set(calibrated) != set(labels):
        raise ValueError('Inconsistent panel, labels or calibration')
    neighbor = {k: r['neighbor'] for k, r in traits.items()}
    owners, mass = design(pools, neighbor)
    samples, status, train, sources = load_data(root, version, labels)
    reference_counts = index(root / 'ref/counts.tsv')
    if any(len(samples[k][fold]) != int(reference_counts[k]['acoustic_' + fold])
           for k in labels for fold in ('train', 'test')):
        raise ValueError('Acoustic counts do not match')
    complete = {c: w for c, w in mass.items() if all(k in train for k in c)}
    selected = {k for k in labels if calibrated[k]['audio_status'] == 'selected'}
    if not selected <= set(train):
        raise ValueError('Selected proxy or insufficient style')
    strict = {c: w for c, w in complete.items() if all(k in selected for k in c)}
    all_stats, counts, near, weights = incidence(mass, neighbor)
    _, n_complete, n_near, tested = incidence(complete, neighbor)
    stats, scores, confusion, rates = assess(complete, neighbor, train, sources)
    sensitivity, *_ = assess(strict, neighbor, train, sources)
    sensitivity.update(selection_source='original_calibration.audio_status', selection_features=17,
                       original_selection_includes_pulse=True, sensitivity_only=True)
    if not scores:
        raise ValueError('No complete quartet')
    covered = sum(complete.values())
    groups, styles, cases = [], [], []
    for i, p in enumerate(pools, 1):
        ids = sorted(p)
        n = len(p)
        direct = sum(k in train for k in ids)
        groups.append(dict(pool=i, members=' '.join(ids), n=n, direct=direct, sets=comb(n, 4),
                           eligible=comb(direct, 4), p_eligible=str(Fraction(comb(direct, 4), comb(n, 4))),
                           neighbor_possible=sum(neighbor[k] in p for k in p)))
        for k in ids:
            if k in rates:
                status[k] = 'included'
            styles.append(dict(pool=i, style=k, name=traits[k]['name'], status=status[k],
                               train=len(samples[k]['train']), test=len(samples[k]['test']),
                               selected=int(k in selected), neighbor=neighbor[k], neighbor_pool=owners[neighbor[k]],
                               sets=counts[k], neighbor_sets=near[k],
                               p_neighbor=str(Fraction(near[k], counts[k])),
                               eligible=n_complete[k], eligible_neighbor=n_near[k],
                               p_eligible=str(Fraction(n_complete[k], counts[k])),
                               p_neighbor_if_eligible=str(Fraction(n_near[k], n_complete[k])) if n_complete[k] else '',
                               target_mass=str(weights[k]), evaluated_mass=str(tested[k] / covered),
                               **rates.get(k, dict.fromkeys(NAMES, ''))))
    for c, w in mass.items():
        cases.append(dict(pool=owners[c[0]], choices=' '.join(c), mass=str(w),
                          eligible=int(c in complete), selected=int(c in strict),
                          evaluated_mass=str(w / covered if c in complete else 0),
                          neighbor_targets=' '.join(k for k in c if neighbor[k] in c),
                          **scores.get(c, dict.fromkeys(('quartet', *NAMES), ''))))
    summary = dict(exploratory_only=True, candidate_folder=version, inputs=hashes, chance=.25,
                   features=FEATURES, primary='complete', pools=len(pools), catalogue=len(labels), direct=len(train), coverage=Counter(status.values()),
                   all=all_stats, complete=stats, selected_count=len(selected), selected_only=sensitivity)
    out.mkdir(parents=True, exist_ok=True)
    for name, data in [('groups', groups), ('styles', styles), ('quartets', cases), ('confusion', confusion)]:
        q.save(out / (name + '.tsv'), data)
    text = json.dumps(summary, indent=2, allow_nan=False)
    (out / 'summary.json').write_text(text + '\n')
    overview(out, summary, groups, styles)
    print(text)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, required=True)
    parser.add_argument('--version', required=True)
    parser.add_argument('--measurements', type=Path, required=True)
    parser.add_argument('--out', type=Path)
    args = parser.parse_args()
    run(args.root, args.version, args.measurements, args.out or args.measurements / 'alternatives')

"""Paired catalogue report. Verification runs offline with the standard library only."""
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
import random
from statistics import fmean, stdev
from inputs import fileset, inputs

ROOT = Path(__file__).resolve().parents[2]
TRAITS = Path(__file__).with_name('traits.tsv')


def read(path):
    with open(path, encoding='utf-8-sig') as file:
        yield from csv.DictReader(file, delimiter='\t')


def index(path, **filters):
    result = {}
    for r in read(path):
        if any(r[k] != v for k, v in filters.items()):
            continue
        if r['style'] in result:
            raise ValueError(f'Duplicate {r["style"]} in {path}')
        result[r['style']] = r
    return result


def digest():
    """Bind the checkpoint to the music implementation and sound bank, independent of git/host."""
    paths = [ROOT / 'engine/CMakeLists.txt']
    for folder in ('engine/src', 'engine/data', 'engine/third_party', 'app/src/main/assets/bank'):
        paths.extend(p for p in (ROOT / folder).rglob('*') if p.is_file() and not p.name.startswith('.'))
    return fileset(ROOT, paths)


def musical_score(rows, n, start):
    expected = {975731 + 7919 * i for i in range(start, start + n)}
    scores = {}
    for r in read(rows / 'songs.tsv'):
        entries = scores.setdefault(r['style'], {})
        seed = int(r['seed'])
        if seed in entries:
            raise ValueError(f'Repeated song in {rows}')
        entries[seed] = 30 * float(r['core']) + 15 * float(r['clean'])
    if any(set(group) != expected for group in scores.values()):
        raise ValueError(f'Wrong seed set in {rows}')
    return scores


def paired(rows, name, weight, new):
    # Sensitivity to the catalogue mix when resampling labels, not independent human votes.
    before, after = [list(map(float, c)) for c in zip(*[(r[weight], r[new]) for r in rows])]
    delta = [y - x for x, y in zip(before, after)]
    rng = random.Random(218469)
    boot = sorted(fmean(rng.choices(delta, k=len(delta))) for _ in range(5000))
    return dict(metric=name, count=len(delta), before=round(fmean(before), 4), after=round(fmean(after), 4),
                delta=round(fmean(delta), 4), lo=round(boot[125], 4), hi=round(boot[-126], 4))


def summary(rows):
    if len(rows) != 150 or {r['style'] for r in rows} != set(index(TRAITS)):
        raise ValueError('Incomplete 150-genre checkpoint')
    for r in rows:
        if not math.isfinite(float(r['paired_upper'])):
            raise ValueError(f'Invalid paired bound {r["style"]}')
        if r['eligible'] not in ('0', '1'):
            raise ValueError('Invalid reference status')
        for key in ('before', 'after', 'check_before', 'check_after'):
            if not 0 <= float(r[key]) <= 100:
                raise ValueError(f'Invalid score {r["style"]} {key}')
        for prefix in ('before', 'after'):
            if r['source'] == 'acoustic' and r['kind'] == 'direct':
                if not 0 <= float(r['audio_' + prefix]) <= 100:
                    raise ValueError(f'Invalid direct audio score {r["style"]}')
            if r['eligible'] == '1':
                audio = float(r['audio_' + prefix])
                combo = float(r['weighted_' + prefix])
                if not 0 <= audio <= 100 or not math.isclose(
                        combo, .65 * float(r[prefix]) + .35 * audio, abs_tol=.00011):
                    raise ValueError('Incorrect or missing weighted score')
            elif r['weighted_' + prefix] != '':
                raise ValueError('Unvalidated audio in weighted score')
    rows = sorted(rows, key=lambda x: float(x['before']))
    eligible = [r for r in rows if r['eligible'] == '1']
    if not eligible:
        raise ValueError('No eligible acoustic references')
    direct = [r for r in rows if r['source'] == 'acoustic' and r['kind'] == 'direct']
    return [paired(rows, 'score', 'before', 'after'),
            paired(rows[:38], 'weakest38', 'before', 'after'),
            paired(rows, 'fresh40', 'check_before', 'check_after'),
            paired(rows[:38], 'fresh40_weakest38', 'check_before', 'check_after'),
            paired(eligible, 'audio', 'audio_before', 'audio_after'),
            paired(eligible, 'weighted', 'weighted_before', 'weighted_after'),
            paired(direct, 'audio_all_direct', 'audio_before', 'audio_after')]


def gate(rows, control):
    stats = summary(rows)
    metrics = {m['metric']: m for m in stats}
    failures = []
    for label in ('score', 'weakest38'):
        m = metrics[label]
        if m['delta'] < 1 or m['lo'] <= 0:
            failures.append(label)
    for label in ('fresh40', 'fresh40_weakest38', 'weighted', 'audio'):
        if metrics[label]['delta'] <= 0:
            failures.append(label)
    if (control['styles'] != metrics['audio']['count'] or not .5 < control['balanced'] <= 1
            or not 0 <= control['p'] < .05):
        failures.append('reference validation')
    for r in rows:
        if float(r['after']) - float(r['before']) < -3 or float(r['paired_upper']) < -2:
            failures.append(r['style'])
    if failures:
        raise ValueError('Failed release checks: ' + ', '.join(failures))
    return stats


def make_rows(folder, candidate):
    folders = [folder / k for k in ('base', candidate, 'base-extra', candidate + '-extra')]
    ranks = [index(p / 'rank.tsv') for p in folders]
    songs = [musical_score(p, 100, 0) if i < 2 else musical_score(p, 40, 100)
             for i, p in enumerate(folders)]
    ref = folder / 'ref'
    data = index(ref/'comparison.tsv', split='test')
    tempo = index(ref/'bpm.tsv', split='test')
    sources = json.loads((ref / 'sources.json').read_text())
    if not all(set(t) == set(index(TRAITS)) for t in [*ranks, *songs, data, tempo, sources]):
        raise ValueError('Incomplete sets of styles')
    for k in sorted(data, key=lambda k: float(ranks[0][k]['proxy'])):
        a, b, x, y = [t[k] for t in ranks]
        r, pulse = data[k], tempo[k]
        if int(r['pairs']) < 2 or int(pulse['pairs']) != 100:
            raise ValueError('Missing pairs: ' + k)
        dif = [songs[1][k][s] - value for s, value in songs[0][k].items()]
        # A screen for large regressions. Use only additive, per-song terms (45 points).
        upper = fmean(dif) + 1.984 * stdev(dif) / math.sqrt(len(dif))
        v, w = float(a['proxy']), float(b['proxy'])
        row = dict(style=k, name=a['name'], before=v, after=w, delta=round(w-v, 4),
                   check_before=x['proxy'], check_after=y['proxy'],
                   diagnosis=a['reason'], remaining=b['reason'], neighbor=b['neighbor'],
                   paired_change=round(fmean(dif), 5), paired_upper=round(upper, 5))
        for key in ('core','clean','separation','acc','lead','space','contrast','lift'):
            row[key + '_before'] = a[key]
            row[key + '_after'] = b[key]
        row.update(source=r['source'], kind=r['kind'], count=sources[k][r['source']]['n'],
                   held_out=r['n'], eligible=r['usable'],
                   audio_before=r['baseline'], audio_after=r['candidate'], audio_delta=r['delta'],
                   pulse_kind=pulse['kind'], pulse_before=pulse['baseline'], pulse_after=pulse['candidate'])
        for key in ('before', 'after'):
            row['weighted_' + key] = (round(.65 * row[key] + .35 * float(row['audio_' + key]), 5)
                                      if r['usable'] == '1' else '')
        row['reason'] = r['reason']
        yield row


def render_table(out, rows, stats):
    def fmt(x):
        return f'{float(x):.2f}'.replace('.', ',')
    def diff(x):
        return ('+' if float(x) > 0 else '') + fmt(x)
    names = ['Partitura, celý katalog', 'Původních 38 nejslabších', 'Dalších 40 skladeb na styl',
             'Dalších 40, původní spodní čtvrtina', 'Zvuk, výběr podle odlišitelnosti',
             'Kombinace všech čtyř složek', 'Zvuk, všechny přímé štítky']
    lines = ['# Porovnání verzí 1.20.0 a 1.21.0', '',
             'Jeden hlas na žánr. Jednotkou jsou body příslušného ukazatele. '
             'Výsledky nejsou procentem věrohodnosti ani úspěšností lidského rozpoznání. '
             'Rozpětí ukazuje citlivost průměrné změny na výběr žánrů při 5 000 opakovaných výběrech s vracením.',
             '', '| Ukazatel | Žánrů | 1.20 | 1.21 | Změna | 95% rozpětí změny |',
             '|---|---:|---:|---:|---:|---:|']
    for title, m in zip(names, stats):
        lines.append(f'| {title} | {m["count"]} | {fmt(m["before"])} | {fmt(m["after"])} | '
                     f'{diff(m["delta"])} | {diff(m["lo"])} až {diff(m["hi"])} |')
    lines.extend(['', '## Všech 150 stylů od nejslabších v původní verzi', '',
                  'První dvě hodnoty vycházejí ze 100 skladeb na styl. Sloupec „Dalších 40“ je změna na jiných zadáních. '
                  'Zvuk je rozdíl při porovnání dvou celých skladeb v každé verzi s oddělenými interprety. '
                  'Pomlčka označuje chybějící přímá data nebo nedostatečnou odlišitelnost. '
                  'Poslední sloupec vybírá podněty pro poslech z nové partitury. '
                  'Například souběžné půltóny mohou být i záměrný průchod.',
                  '', '[Jak číst výsledky](README.md) · [Podrobná data](results.tsv) · '
                  '[Poslech naslepo](https://garon.cz/musicgenerator/poslech/121/)', '',
                  '| Žánr | 1.20 | 1.21 | Změna | Dalších 40 | Zvuk | Co zkontrolovat |',
                  '|---|---:|---:|---:|---:|---:|---|'])
    for r in rows:
        acoustic = diff(r['audio_delta']) if r['eligible'] == '1' else '—'
        extra = float(r['check_after']) - float(r['check_before'])
        lines.append(f'| {r["name"]} | {fmt(r["before"])} | {fmt(r["after"])} | {diff(r["delta"])} | '
                     f'{diff(extra)} | {acoustic} | {r["remaining"]} |')
    (out / 'results.md').write_text('\n'.join(lines)+'\n', encoding='utf-8')


def verify(out):
    manifest = json.loads((out / 'checkpoint.json').read_text())
    actual = hashlib.sha256((out / 'results.tsv').read_bytes()).hexdigest()
    if digest() != manifest['engine'] or actual != manifest['results']:
        raise ValueError('Music or results changed. Re-run the paired comparison.')
    stats = gate(list(read(out/'results.tsv')), manifest['validation'])
    if stats != manifest['summary']:
        raise ValueError('Summary does not match the paired results')
    print('150 styles checked, score, weakest 38, fresh seeds and validated audio passed.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=ROOT/'.local/121')
    parser.add_argument('--candidate', default='after')
    parser.add_argument('--out', type=Path, default=ROOT/'docs/fidelity')
    parser.add_argument('--verify', action='store_true', help='Check existing report, no local data needed')
    args = parser.parse_args()
    if args.verify:
        verify(args.out)
        return
    origin = inputs(args.root / 'base', args.root / args.candidate, args.root / 'ref')
    if origin != json.loads((args.root / 'ref/inputs.json').read_text()):
        raise ValueError('The acoustic measurements belong to a different candidate or reference set.')
    rows = list(make_rows(args.root, args.candidate))
    holdout = json.loads((args.root / 'ref/holdout.json').read_text())
    control = next(t for t in holdout if t['source'] == 'acoustic_eligible')
    stats = summary(rows)
    for m in stats:
        print(m)
    out = args.out
    out.mkdir(exist_ok=True, parents=True)
    with (out / 'results.tsv').open('w', encoding='utf-8') as file:
        w = csv.DictWriter(file, fieldnames=rows[0], delimiter='\t', lineterminator='\n')
        w.writeheader()
        w.writerows(rows)
    render_table(out, rows, stats)
    gate(rows, control)
    meta = dict(engine=digest(), results=hashlib.sha256((out/'results.tsv').read_bytes()).hexdigest(),
                baseline=(args.root / 'base/revision').read_text().strip(),
                inputs=origin, summary=stats, validation=control, controls=holdout)
    (out/'checkpoint.json').write_text(json.dumps(meta, indent=2)+'\n')
    verify(out)


if __name__ == '__main__':
    main()

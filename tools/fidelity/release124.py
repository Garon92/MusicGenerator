"""Offline publication check for 1.24. The table in docs/fidelity/124/genres.tsv says how high a genre recogniser places
every genre of the previous and of the new version. This script binds the table to the engine and the bank it was measured
with, recomputes the summary and refuses a release that lost ground. It needs no recordings and no packages."""
import argparse
import csv
import json
import math
from pathlib import Path
from statistics import fmean, median

from inputs import fileset
from report import ROOT, TRAITS, digest, index

OUT = ROOT / 'docs/fidelity/124'
FIELDS = ['style', 'name', 'group', 'written', 'before', 'after', 'spectrum_before', 'spectrum_after', 'heard']


def ensure(condition, text):
    if not condition:
        raise ValueError(text)


def table(out):
    with (out / 'genres.tsv').open(encoding='utf-8') as file:
        reader = csv.DictReader(file, delimiter='\t')
        ensure(reader.fieldnames == FIELDS, 'Unknown columns')
        rows = list(reader)
    names = index(TRAITS)
    ensure(len(rows) == 150 and {r['style'] for r in rows} == set(names), 'Incomplete catalogue')
    for r in rows:
        for side in ('before', 'after'):
            place, error = float(r[side]), float(r['spectrum_' + side])
            ensure(1 <= place <= 150 and place == int(place), 'Impossible place of ' + r['style'])
            ensure(math.isfinite(error) and 0 <= error < 30, 'Impossible spectrum of ' + r['style'])
        ensure(r['written'] in ('0', '1') and r['heard'] in names, 'Unknown entry for ' + r['style'])
        ensure((r['after'] == '1') == (r['heard'] == r['style']), 'The nearest genre contradicts the place of ' + r['style'])
    return rows


def places(rows, side):
    v = [int(r[side]) for r in rows]
    return dict(median=median(v), mean=round(fmean(v), 2), first=sum(x == 1 for x in v), top3=sum(x <= 3 for x in v),
                top10=sum(x <= 10 for x in v), beyond40=sum(x > 40 for x in v),
                spectrum=round(fmean(float(r['spectrum_' + side]) for r in rows), 3))


def summary(rows):
    result = dict(genres=len(rows), written=sum(r['written'] == '1' for r in rows), before=places(rows, 'before'), after=places(rows, 'after'),
                  closer=sum(int(r['after']) < int(r['before']) for r in rows), same=sum(r['after'] == r['before'] for r in rows),
                  further=sum(int(r['after']) > int(r['before']) for r in rows))
    a, b = result['before'], result['after']
    ensure(b['median'] < a['median'] and b['mean'] < a['mean'] and b['top3'] > a['top3'] and b['top10'] > a['top10'] and
           b['beyond40'] < a['beyond40'], 'The catalogue lost ground')
    ensure(b['spectrum'] < a['spectrum'], 'The mixes moved away from the recordings')
    ensure(result['closer'] > 2 * result['further'], 'Too many genres got worse')
    return result


def verify(out=OUT, record=False, engine=None):
    current = dict(engine=engine or digest(), table=fileset(out, [out / 'genres.tsv']), results=summary(table(out)))
    path = out / 'release.json'
    if record:
        path.write_text(json.dumps(current, indent=2, allow_nan=False) + '\n', encoding='utf-8')
        return current['results']
    saved = json.loads(path.read_text(encoding='utf-8'))
    ensure(saved['engine'] == current['engine'], 'The engine or the bank changed after the measurement')
    ensure(saved['table'] == current['table'], 'The table changed after the measurement')
    ensure(saved == current, 'Release statistics mismatch')
    return current['results']


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--record', action='store_true', help='write release.json for the present engine and table')
    print(json.dumps(verify(record=parser.parse_args().record), indent=2))

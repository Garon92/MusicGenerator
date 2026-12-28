"""Duration-weighted score tempi versus frozen test artists. No new audio or listener data.

The raw BPM quantiles retain half-time and double-time differences. The existing
circular W1 tempo_gap folds octaves, so two very different ranges can have a small
gap. Both summaries use equal weight per song or artist and then equal weight
per style. Reused test artists do not constitute a new independent test.
"""
import argparse
from collections import Counter
import json
import math
from pathlib import Path
from statistics import fmean, median

import numpy as np
from inputs import fileset
from measure import save
from references import LABELS, read_samples, tempo_gap
from report import index

PANELS = {'main': (0, 100), 'fresh': (410, 40), 'study': (2000, 100)}
REFERENCES = ('acoustic.tsv', 'artists.tsv', 'counts.tsv')


def tempos(path, styles, start, count):
    """Match references.read_generated arithmetic and reject truncated/duplicate seed sets."""
    seeds = [str(975731 + 7919 * i) for i in range(start, start+count)]
    expected = {(k, s) for k in styles for s in seeds}
    result = {k: {} for k in styles}
    previous = None
    with path.open() as file:
        if file.readline().split('\t')[:7] != ['style','seed','section','start','seconds','bars','bpm']:
            raise ValueError(f'Unexpected score header in {path}')
        for line in file:
            style, seed, _, elapsed, seconds, _, bpm, _ = line.split('\t', 7)
            key = style, seed
            if key != previous:
                if key not in expected:
                    raise ValueError(f'Unexpected or repeated song {key}')
                expected.remove(key)
                previous = key
                duration = weighted = 0.
            length, rate = float(seconds), float(bpm)
            if (not math.isclose(float(elapsed), duration, abs_tol=.0001) or
                    not math.isfinite(length*rate) or length <= 0 or rate <= 0):
                raise ValueError(f'Invalid tempo, duration or section order for {key}')
            duration += length
            weighted += length*rate
            result[style][seed] = weighted/duration
    if expected:
        raise ValueError(f'Missing {len(expected)} scores in {path}')
    return {k:[values[s] for s in seeds] for k, values in result.items()}


def reference(label, sources):
    """Prefer a direct artist sample, then direct acoustic. Substitutes are separate."""
    style = label['style']
    for proxy in (False, True):
        for name, tag in [('artist','artist'), ('acoustic','recording')]:
            if (label['proxy'] in ('both', tag)) != proxy:
                continue
            rows = sources[name].get(style, {}).get('test', [])
            if len(rows) < 4:
                continue
            sample = [float(r['tempo']) for r in rows]
            text = label[tag+'_tag']
            if not text or not all(math.isfinite(x) and x > 0 for x in sample):
                raise ValueError(f'Invalid reference {style}')
            return ('proxy' if proxy else 'direct'), name, text, sample
    raise ValueError(f'No eligible reference for {style}')


def check_calibration(row, original):
    observed = (row['source'], row['fresh_gap_old'], row['fresh_gap_new'])
    if row['kind'] == 'proxy':
        valid = not any(original[k] for k in ('bpm_source','bpm_old','bpm_new'))
    else:
        valid = observed == (original['bpm_source'], float(original['bpm_old']), float(original['bpm_new']))
    if not valid:
        raise ValueError('Different calibration tempo result for '+row['style'])


def quantiles(row, prefix, values):
    for point, x in zip((10,50,90), np.quantile(values, [.1, .5, .9])):
        row[f'{prefix}_bpm_p{point}'] = round(float(x), 4)


def summary(rows, panel):
    old, new = [[r[f'{panel}_gap_{tag}'] for r in rows] for tag in ('old','new')]
    return dict(styles=len(rows), old_mean=round(fmean(old),5), new_mean=round(fmean(new),5),
                old_median=round(median(old),5), new_median=round(median(new),5),
                closer=sum(b<a for a,b in zip(old,new)), same=sum(b==a for a,b in zip(old,new)),
                farther=sum(b>a for a,b in zip(old,new)))


def control(rows, pooled, samples):
    """Exact mean over every wrong assignment within family and source, without proxies."""
    matched = []
    for r in rows:
        other = [s['style'] for s in rows if r['kind'] == s['kind'] == 'direct' and
                 r['style'] != s['style'] and r['family'] == s['family'] and r['source'] == s['source']]
        r['other_labels'] = len(other)
        for tag in ('old','new'):
            values = pooled[tag][r['style']]
            r['other_gap_'+tag] = round(fmean(float(tempo_gap(values, samples[k])) for k in other),5) if other else ''
        if other:
            matched.append(r)
    result = dict(styles=len(matched), comparisons=sum(r['other_labels'] for r in matched),
                  excluded_singletons=sorted(r['style'] for r in rows if r['kind']=='direct' and not r['other_labels']))
    for tag in ('old','new'):
        own = [r['pooled_gap_'+tag] for r in matched]
        wrong = [r['other_gap_'+tag] for r in matched]
        result[tag] = dict(matched=round(fmean(own),5), mismatched=round(fmean(wrong),5),
                           advantage=round(fmean(wrong)-fmean(own),5),
                           closer_than_average_wrong=sum(x<y for x,y in zip(own,wrong)))
    return result


def compare(root, version, out, calibration):
    labels = index(LABELS)
    originals = index(calibration/'calibration.tsv')
    manifest = json.loads((calibration/'calibration.json').read_text())['artifacts']
    ref = root/'ref'
    if fileset(ref, [ref/k for k in REFERENCES]) != manifest['reference']:
        raise ValueError('Different reference sets')
    if len(labels)!=150 or set(labels)!=set(originals):
        raise ValueError('Missing labels')
    used = set()
    sources = {k:read_samples(ref,k,used) for k in ('acoustic','artist')}
    panels, files = {}, []
    for name, (start,count) in PANELS.items():
        panels[name] = {}
        for tag, folder in [('old','base'), ('new',version)]:
            group = {'main':folder, 'fresh':folder+'-fresh', 'study':'study-'+folder}[name]
            path = root/group/'probe.tsv'
            panels[name][tag] = tempos(path,labels,start,count)
            files.append(path)
    pooled = {tag:{k:[x for p in panels.values() for x in p[tag][k]] for k in labels}
              for tag in ('old','new')}
    panels['pooled'] = pooled
    rows, samples = [], {}
    for k, label in sorted(labels.items()):
        kind, source, tag, sample = reference(label, sources)
        if int(originals[k][source+'_test']) != len(sample):
            raise ValueError('Reference count mismatch: '+k)
        samples[k] = sample
        row = dict(style=k,name=originals[k]['name'],family=label['family'],kind=kind,source=source,
                   reference_label=tag,test_artists=len(sample))
        quantiles(row,'reference',sample)
        for panel, groups in panels.items():
            for side, scores in groups.items():
                quantiles(row, panel+'_'+side,scores[k])
                row[f'{panel}_gap_{side}'] = round(float(tempo_gap(scores[k],sample)),5)
        check_calibration(row, originals[k])
        rows.append(row)
    direct = [r for r in rows if r['kind']=='direct']
    summary_data = dict(
        version=version, styles=len(rows), direct=len(direct), direct_test_artists=sum(r['test_artists'] for r in direct),
        direct_sources=dict(Counter(r['source'] for r in direct)),
        proxies={r['style']:r['reference_label'] for r in rows if r['kind']=='proxy'},
        reference=manifest['reference'], probe_inputs=fileset(root,files),
        batches={p:dict(start=i,songs_per_style=n) for p,(i,n) in PANELS.items()},
        fresh_matches_calibration=len(direct),
        units='Raw BPM p10/p50/p90 per song or artist. Gap is octave-folded circular W1 on log2 BPM, '
              'scaled as 100*(2**W1-1). Smaller is closer. This is not a recognition or listening score.',
        weighting='Duration-weighted section BPM per song. Equal weight per song, test artist and style in turn. '
                  'Only direct labels enter aggregates. Pooled uses all 240 songs per style.',
        direct_gap={p:summary(direct,p) for p in panels},
        control_method='Each style versus every other direct test label sharing its family and source, '
                       'averaged first within style, then across styles. Uses pooled songs. No listener data.',
        control=control(rows,pooled,samples))
    out.mkdir(parents=True,exist_ok=True)
    for row in rows:
        row['kind']=row.pop('kind')
    save(out/'tempo.tsv', rows)
    (out/'tempo.json').write_text(json.dumps(summary_data,ensure_ascii=False,indent=2,allow_nan=False)+'\n')
    print(json.dumps(summary_data,ensure_ascii=False,indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',type=Path,required=True)
    parser.add_argument('--version',default='app')
    parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--calibration',type=Path,help='Defaults to the parent of --out')
    args = parser.parse_args()
    compare(args.root,args.version,args.out,args.calibration or args.out.parent)

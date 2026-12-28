"""Two auxiliary score checks against disjoint test artists, outside audio scoring.

Pitched attacks on sampled acoustic instruments are not a recording's acousticness.
The fraction of triple bars is not the fraction of artist medians equal to three.
Compare the order of styles only. No fitted model and no listener or release score.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
from statistics import median, fmean

import numpy as np
from association122 import DRAWS, RNG_SEED, permutations, ranks
from inputs import fileset
from measure import save
from references import LABELS, read_samples, table
from report import index

SEEDS = tuple(str(975731+7919*i) for i in range(410,450))
SIDES = ('old','new')


def scores(path,probe,labels,seeds=SEEDS):
    """Cross-check bars and pitched attacks of every song against sections.cpp."""
    expected = {(k,s):[0,0] for k in labels for s in seeds}
    for r in table(probe):
        key = r['style'],r['seed']
        if key not in expected:
            raise ValueError('Unexpected score seed or style')
        expected[key][0] += int(r['bars'])
        expected[key][1] += int(r['attacks'])-int(r['kit'])
    results = {k:[] for k in labels}
    for r in table(path):
        k,s = r['style'],r['seed']
        bars,triple,notes,acoustic = (int(r[f]) for f in ('bars','triple','pitched','acoustic'))
        if (expected.pop((k,s),None)!=[bars,notes] or bars<=0 or notes<=0 or
                not 0<=triple<=bars or not 0<=acoustic<=notes):
            raise ValueError(f'Unmatched score or invalid counts {k} {s}')
        results[k].append((acoustic/notes,triple/bars))
    if expected:
        raise ValueError('Missing score')
    return {k:tuple(map(fmean,zip(*pairs))) for k,pairs in results.items()}


def reference(label,artists):
    test = artists.get('test',[])
    if label['proxy'] in ('both','artist'):
        return 'proxy','',''
    if not test:
        return 'missing','',''
    acoustic = [float(r['acousticness']) for r in test]
    meters = [float(r['time_signature']) for r in test]
    if (any(not 0<=a<=1 for a in acoustic) or any(not 1<=m<=7 for m in meters)):
        raise ValueError('Malformed artist data')
    return ('direct' if len(test)>=4 else 'insufficient',median(acoustic),fmean(m==3 for m in meters))


def summarize(rows,metric,reference_field):
    """Same whole-style assignments in both versions, with average ranks for ties."""
    families = np.array([r['family'] for r in rows])
    result = dict(metric=metric)
    for tag in SIDES:
        obs = np.array([[r[reference_field],r[tag+'_'+metric]] for r in rows])
        if min(len(np.unique(col)) for col in obs.T)<2:
            result[tag] = dict(status='constant')
            continue
        x,y = ranks(obs).T
        actual = np.sum(x*y)
        stats = result[tag] = dict(rho=round(float(actual),7))
        for family in (False,True):
            indices = permutations(families,family)[1:]
            null = np.sum(x[indices]*y,axis=1)
            stats['family' if family else 'global'] = dict(
                mean=round(float(null.mean()),7),p_upper=(1+int(np.sum(null>=actual-1e-12)))/(len(null)+1))
    return result


def compare(root,version,calibration,out):
    labels = index(LABELS)
    baseline = index(calibration/'calibration.tsv')
    manifest = json.loads((calibration/'calibration.json').read_text())['artifacts']
    ref = root/'ref'
    if fileset(ref,[ref/k for k in ('acoustic.tsv','artists.tsv','counts.tsv')])!=manifest['reference']:
        raise ValueError('Reference mismatch')
    if len(labels)!=150 or set(labels)!=set(baseline):
        raise ValueError('Style mismatch')
    used = set()
    read_samples(ref,'acoustic',used)
    artists = read_samples(ref,'artist',used)
    groups = {}
    for tag,name in zip(SIDES,('base',version)):
        paths = [root/d/f for d in (name,name+'-fresh') for f in ('rank.tsv','songs.tsv','probe.tsv')]
        paths.extend((root/(name+'-fresh')/'audio').glob('*.json'))
        if fileset(root,paths)!=manifest[tag]:
            raise ValueError('Calibration inputs changed for '+tag)
        groups[tag] = scores(out/(tag+'.tsv'),root/(name+'-fresh')/'probe.tsv',labels)
    rows = []
    for k,label in sorted(labels.items()):
        records = artists.get(k,{})
        n = len(records.get('test',[]))
        base = baseline[k]
        if n!=int(base['artist_test']):
            raise ValueError('Artist count mismatch: '+k)
        status,a,m = reference(label,records)
        row = dict(style=k,name=base['name'],family=label['family'],audio_status=base['audio_status'],
                   artist_status=status,artist_test=n,artist_acousticness_median=a,
                   artists_median_meter_three=m)
        for tag in SIDES:
            row[tag+'_acoustic_source_share'],row[tag+'_triple_bar_share'] = groups[tag][k]
        rows.append(row)
    summary = dict(version=version,first_index=410,songs_per_style=len(SEEDS),shuffle_seed=RNG_SEED,
                   draws=DRAWS,reference=manifest['reference'],calibration_inputs={k:manifest[k] for k in SIDES},
                   probe_output=fileset(out,[out/(tag+'.tsv') for tag in SIDES]),
                   probe_source=fileset(Path(__file__).parent,[Path(__file__).with_suffix('.cpp')]),
                   units='Spearman across styles, within-style artist median vs mean per-song share of pitched '
                         'attacks on acoustic sample banks, and proportion of artist median meters equal to three '
                         'vs mean per-song share of three-beat bars. No fitted model, acoustic or listening score.',
                   note='Reuse of previous artist splits. Permutation tails describe each version vs shuffled '
                        'labels. They do not test improvement between versions. No multiplicity correction.')
    for group in ('all','without_direct_audio','with_direct_audio'):
        batch = [r for r in rows if group=='all' or
                 (r['audio_status'] in ('selected','exploratory'))==(group=='with_direct_audio')]
        direct = [r for r in batch if r['artist_status']=='direct']
        summary[group] = dict(styles=len(batch),coverage=dict(Counter(r['artist_status'] for r in batch)),
                              excluded=[r['style'] for r in batch if r['artist_status']!='direct'],
                              artists=sum(r['artist_test'] for r in direct),
                              timbre=summarize(direct,'acoustic_source_share','artist_acousticness_median'),
                              meter=summarize(direct,'triple_bar_share','artists_median_meter_three'))
        print(group,summary[group])
    save(out/'timbre.tsv',rows)
    (out/'summary.json').write_text(json.dumps(summary,indent=2,allow_nan=False)+'\n')


if __name__=='__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root',required=True,type=Path)
    p.add_argument('--version',default='app')
    p.add_argument('--calibration',required=True,type=Path)
    p.add_argument('--out',required=True,type=Path,help='Directory containing old.tsv and new.tsv from timbre122.cpp')
    compare(**vars(p.parse_args()))

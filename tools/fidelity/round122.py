"""Diagnostic matched study of the seven revisions. No listening scores are inferred."""
from collections import defaultdict
from hashlib import sha256
import argparse
import json
from pathlib import Path
from statistics import fmean

import numpy as np
from audio import DESCRIPTORS
from calibration import AXES, calibrated
from inputs import fileset
from measure import save
from references import LABELS, evaluate, read_samples
from report import TRAITS, index, musical_score, read

TARGETS = ('chiptune', 'videogamemusic', 'dnb', 'garage', 'punk', 'ragtime', 'flamenco')
START, COUNT, RENDERS = 2000, 100, 12


def inspect_run(folder, labels):
    rank = index(folder/'rank.tsv')
    if set(rank) != labels or set(musical_score(folder, COUNT, START)) != labels:
        raise ValueError(f'Incomplete score panel in {folder}')
    signature = {k:sha256() for k in labels}
    seeds = [str(975731 + 7919*i) for i in range(START, START+COUNT)]
    lengths = {}
    for r in read(folder/'probe.tsv'):
        key = r['style'], r['seed']
        signature[key[0]].update(json.dumps(r,sort_keys=True).encode()+b'\n')
        lengths[key] = int(float(r['start']) + float(r['seconds']))
    if set(lengths) != {(k,s) for k in labels for s in seeds}:
        raise ValueError(f'Score coverage mismatch in {folder}')
    expected = {(k,s) for k in TARGETS for s in seeds[:RENDERS]}
    sounds = defaultdict(dict)
    files = sorted((folder/'audio').glob('*.json'))
    for path in files:
        r = json.loads(path.read_text())
        key = r['style'], str(r['seed'])
        if key not in expected or lengths[key] != r['seconds'] or r['seconds'] < 1:
            raise ValueError(f'Unexpected recording or duration in {path}')
        expected.remove(key)
        features = r['features']
        if (set(features) != set(DESCRIPTORS)|{'low','middle_low','middle_high','high'}
                or not np.isfinite(list(features.values())).all()):
            raise ValueError(f'Invalid descriptors in {path}')
        sounds[key[0]][key[1]] = features
    if expected:
        raise ValueError(f'Missing {len(expected)} recordings in {folder}')
    sound = {k:[sounds[k][s] for s in seeds[:RENDERS]] for k in TARGETS}
    inputs = fileset(folder, files + [folder/(k+'.tsv') for k in ('probe','rank','songs')])
    return rank, {k:v.hexdigest() for k,v in signature.items()}, sound, inputs


def distances(train, test, arrays, limits):
    row, pairs = {}, {}
    for axis, dims in {'relative':list(range(train.shape[1])), **AXES}.items():
        values = {name:[] for name in arrays}
        for i in range(0, RENDERS, 2):
            cols = [train[:,dims], test[:,dims], arrays['base'][i:i+2,dims]]
            for name in arrays:
                (_, value), limit = calibrated(*cols, arrays[name][i:i+2,dims])
                if abs(float(limits[axis+'_p95']) - limit) > 1e-5:
                    raise ValueError('Different calibration')
                values[name].append(value)
        for name, sequence in values.items():
            row[axis+'_'+name] = round(fmean(sequence),5)
        if axis=='relative':
            pairs = values
    for name in ('base','rc'):
        row['closer_than_'+name] = sum(a<b for a,b in zip(pairs['trial'],pairs[name]))
    return row, pairs


def run(root, trial, refs, original, out):
    labels = set(index(TRAITS))
    first = index(original/'calibration.tsv')
    calibration = json.loads((original/'calibration.json').read_text())
    profile = calibration.get('profile','legacy17')
    if profile not in ('legacy17','comparable16'):
        raise ValueError('Unknown acoustic profile')
    expected = calibration['artifacts']['reference']
    if fileset(refs,[refs/f for f in ('artists.tsv','counts.tsv','acoustic.tsv')]) != expected:
        raise ValueError('Different reference sets')
    versions = {k:inspect_run(root/('study-'+s), labels) for k,s in
                [('base','base'), ('rc','rc'), ('trial',trial)]}
    changed = {k for k in labels if versions['rc'][1][k]!=versions['trial'][1][k]}
    if changed-set(TARGETS):
        raise ValueError(f'Unexpected changes in section summaries: {changed-set(TARGETS)}')
    convert, matrices, _, _ = evaluate(index(LABELS),'acoustic',read_samples(refs,'acoustic',set()),True,
                                     omit_pulse=profile=='comparable16')
    acoustic, pairs, scores = [], [], []
    for k in sorted(labels):
        scores.append(dict(style=k, name=first[k]['name'], sections_changed=int(k in changed),
                           **{name:float(v[0][k]['proxy']) for name,v in versions.items()}))
    for k in TARGETS:
        values, sample = distances(matrices['train'][k], matrices['test'][k],
                                   {name:convert(v[2][k]) for name,v in versions.items()}, first[k])
        acoustic.append(dict(style=k, name=first[k]['name'], scope=first[k]['audio_status'], **values))
        for i in range(RENDERS//2):
            pairs.append(dict(style=k, index1=START+2*i, index2=START+2*i+1,
                              **{name:seq[i] for name,seq in sample.items()}))
    out.mkdir(exist_ok=True,parents=True)
    save(out/'audio.tsv',acoustic)
    save(out/'pairs.tsv',pairs)
    save(out/'scores.tsv',scores)
    report = dict(variant=trial, profile=profile, start=START, scores_per_style=COUNT, audio_per_target=RENDERS,
                  references=expected, observations={k:v[3] for k,v in versions.items()},
                  section_changes=sorted(changed),
                  average_score={k:round(fmean(row[k] for row in scores),5) for k in versions})
    (out/'inputs.json').write_text(json.dumps(report,indent=2)+'\n')
    print(report['average_score'], 'sections changed:', sorted(changed))
    for r in acoustic:
        print(r['style'], *(r['relative_'+k] for k in versions), 'closer than rc', r['closer_than_rc'])


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path)
    p.add_argument('trial')
    p.add_argument('refs',type=Path)
    p.add_argument('original',type=Path)
    p.add_argument('out',type=Path)
    run(**vars(p.parse_args()))

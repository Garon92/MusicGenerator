"""Recheck aggregate release evidence offline. No recordings or listener IDs in CI."""
from collections import Counter
import json
from pathlib import Path
import sys
from inputs import fileset
from report import ROOT, TRAITS, digest, gate, index

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / 'panel'))
from sources import check_sources
from evaluate import FIELDS, WEIGHTS, verdict, weighted, wilson


def measurement_digest():
    names = ('calibration.py', 'references.py', 'report.py', 'audio.py', 'measure.py',
             'sections.cpp', 'studio.py', 'traits.tsv', 'references-labels.tsv', 'verify122.py')
    return fileset(HERE, [HERE / name for name in names])


def evidence(measurements, out):
    scripts = ('audit122.py', 'panel/evaluate.py', 'panel/seal.py', 'panel/clips.py',
               'panel/write_page.py', 'panel/template.html', 'panel/groups.txt', 'panel/sources.py')
    return dict(measurements=fileset(measurements, [folder / ('calibration.' + fmt)
                                                   for folder in (measurements,measurements/'legacy17')
                                                   for fmt in ('tsv', 'json')]),
                listening=fileset(out, [out / 'listening.tsv']),
                scoring=fileset(HERE, [HERE / name for name in scripts]))


def check_previous_rules(rows, validation):
    # Apply the existing comparison criteria without replacing the 1.21
    # checkpoint. Preserve every failure, even if a human panel is pending.
    tests=[]
    for r in rows:
        selected=r['audio_status']=='selected'
        t=dict(style=r['style'],kind='direct' if r.get('audio_new') not in ('',None) else '',
               source='acoustic',eligible=str(int(selected)),paired_upper=r['paired_upper'])
        for suffix,key in [('before','old'),('after','new')]:
            t[suffix]=float(r['score_'+key])
            t['check_'+suffix]=float(r['fresh_'+key])
            t['audio_'+suffix]=float(r['audio_'+key]) if t['kind'] else ''
            t['weighted_'+suffix]=.65*t[suffix]+.35*t['audio_'+suffix] if selected else ''
        tests.append(t)
    try:
        return dict(passed=True,metrics=gate(tests,validation))
    except ValueError as e:
        if not str(e).startswith('Failed release checks:'):
            raise
        return dict(passed=False,error=str(e))


def group_result(row, key):
    """Reconstruct a verdict from anonymous counts, rates and rating averages."""
    check_sources(row, key, FIELDS, weighted)
    n = int(row[key + '_votes'])
    rated = int(row[key + '_rated'])
    if not 0 <= rated <= n:
        raise ValueError('Impossible number of completed ratings')
    clips = int(row[key + '_examples'])
    correct = int(row[key + '_correct'])
    if n == 0 and clips == 0 and correct == 0:
        return None
    if not (1 <= clips <= n and 0 <= correct <= n):
        raise ValueError('Impossible listener or example counts')
    rate = float(row[key + '_recognition'])
    balanced = float(row[key + '_balanced_recognition'])
    if rate != correct / n or not 0 <= balanced <= 1:
        raise ValueError('Invalid recognition')
    result = dict(n=n, rated=rated, clips=clips, correct=correct, recognition=rate, interval=wilson(correct, n),
                  balanced_recognition=balanced)
    if key == 'candidate' and rated:
        for prefix in ('', 'balanced_'):
            means = {k:float(row[prefix+k]) for k in FIELDS}
            value = weighted(list(means.values()))
            if value != float(row[key+'_'+prefix+'score']):
                raise ValueError('Incorrect weighting of listener marks')
            result[prefix+'ratings'] = means
            result[prefix+'score'] = value
    return result


def verify(out):
    status = json.loads((out/'status.json').read_text())
    calibration = json.loads((out/'calibration.json').read_text())
    if not (digest() == status['engine'] == calibration['artifacts']['engine']):
        raise ValueError('The music engine or instrument bank has changed')
    if (measurement_digest() != calibration['artifacts']['measurement']
            or evidence(out, out) != status['evidence']):
        raise ValueError('Changed measurement, scoring or listening files')
    scores, votes = index(out/'calibration.tsv'), index(out/'listening.tsv')
    if set(scores) != set(index(TRAITS)) or set(votes) != set(scores) or len(scores) != 150:
        raise ValueError('Missing styles')
    previous = check_previous_rules(scores.values(), calibration['validation'])
    if not previous['passed'] or previous != calibration['previous_rules'] or not status['previous_rules']:
        raise ValueError('Failed the original paired comparison')
    legacy = json.loads((out/'legacy17/calibration.json').read_text())
    original = index(out/'legacy17/calibration.tsv')
    if (calibration.get('profile')!='comparable16' or legacy.get('profile')!='legacy17'
            or set(original)!=set(scores) or legacy['artifacts']!=calibration['artifacts']):
        raise ValueError('Acoustic profiles must use the same recordings')
    regression = check_previous_rules(original.values(),legacy['validation'])
    if not regression['passed'] or regression!=legacy['previous_rules']:
        raise ValueError('Failed legacy regression check')
    if status['weights'] != dict(zip(FIELDS, WEIGHTS)) or status['styles'] != len(scores):
        raise ValueError('Unexpected questionnaire or catalogue')
    counts, totals = Counter(), Counter()
    for style, row in votes.items():
        state = verdict(group_result(row, 'candidate'), group_result(row, 'reference'),
                        group_result(row, 'base'))
        if row['status'] != state:
            raise ValueError('Inconsistent listening result for ' + style)
        counts[state] += 1
        for key in ('candidate_votes', 'reference_votes', 'candidate_rated', 'reference_rated'):
            totals[key] += int(row[key])
    if counts != status['status'] or any(status[k] != n for k,n in totals.items()):
        raise ValueError('Incorrect listening totals')
    if counts['observed_target'] != len(scores) or not status['all_observed']:
        raise ValueError(f'No release. Listening criteria met for {counts["observed_target"]}/150 styles. {dict(counts)}')


if __name__ == '__main__':
    try:
        verify(ROOT/'docs/fidelity/122-rc4')
    except ValueError as exc:
        raise SystemExit(str(exc))
    print('All 150 styles passed both the paired comparison and listening checks.')

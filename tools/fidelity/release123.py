"""Offline publication checks for the 1.23 solo changes. No listening scores."""
import argparse
import csv
import io
import json
import math
import re
from pathlib import Path
from statistics import median, fmean

import release122 as previous
from inputs import fileset
from report import ROOT, TRAITS, digest, index, paired, read
from release122 import ensure
from verify122 import measurement_digest

HERE = Path(__file__).resolve().parent
OUT = ROOT / 'docs/fidelity/123'
OLD = previous.OUT
CHANGED = set("""dancehall reggaeton dub reggae poprap gangsterrap rap modernhiphop
numetal alternativerock rock metalcore chiptune salsa cumbia gospel soul swing""".split())
CONTROL = 'flamenco'


def snapshot(out):
    files = [p for p in out.rglob('*') if p.suffix in ('.tsv', '.json') and p.name != 'release.json']
    scripts = [p for p in HERE.iterdir() if p.suffix in ('.py', '.cpp', '.sh') and '123' in p.name]
    archived = previous.snapshot(OLD)
    return dict(engine=digest(), measurement=measurement_digest(), checks=fileset(HERE, scripts),
                previous=archived['tables'], helpers=archived['checks'],
                tables=fileset(out,files))


def arrangement(out):
    expected = {(r['style'],r['seed']):r['touch_sha256'] for r in read(OLD/'arrangement.tsv')}
    rows = list(read(out/'arrangement.tsv'))
    ensure(len(rows)==len(expected)==300 and set(expected)=={
        (k,str(975731+7919*i)) for k in index(TRAITS) for i in (410,411)}, 'Incomplete arrangements')
    for r in rows:
        digest = expected.pop((r['style'],r['seed']), None)
        current = r['current_sha256']
        ensure(digest==r['touch_sha256'] and re.fullmatch('[a-f0-9]{64}', current),
               'Unmatched mixer record')
        changed = r['style'] in CHANGED
        ensure((current!=digest)==changed and int(r['changed'])==int(r['target'])==changed,
               'Unexpected change to arrangement for '+r['style'])
    return len(rows) - 2*len(CHANGED)


def batches(out, primary):
    # Same 1.21 gates, plus pairwise comparisons with the actual previous build.
    scores = previous.scores(out, set(primary), primary)
    saved = {(r['start'],r['style']):r for r in read(OLD/'scores.tsv')}
    for start in scores:
        batch = index(out/'scores.tsv', start=start)
        for k,r in batch.items():
            source = saved[start,k]
            ensure((source['base'],source['app'])==(r['base'],r['previous']), 'Wrong 1.22 scores')
            same = r['previous_sha256']==r['app_sha256']
            ensure(same==(k not in CHANGED), 'Unexpected section change for '+k)
            ensure(all(re.fullmatch('[a-f0-9]{64}',r[col+'_sha256']) and
                       0<=float(r[col+'_music'])<=45 for col in ('app','previous')),
                   'Invalid raw sections')
            ensure(not same or r['previous_music']==r['app_music'], 'Changed music score with identical sections')
        values = [batch[k] for k in sorted(CHANGED)]
        for field in ('','_music'):
            stats = paired(values, 'target'+field, 'previous'+field, 'app'+field)
            ensure(stats['delta']>0, 'Lost musical structure in '+start)
            scores[start]['target'+field] = stats
        ensure(fmean(float(r['app'])-float(r['previous']) for r in batch.values())>0,
               'Catalogue score regression')
    return scores


def distance(rows, name, before, after):
    data = [rows[k] for k in sorted(CHANGED)]
    stats = paired(data, name, before, after)
    stats['closer'] = sum(float(r[after])<float(r[before]) for r in data)
    ensure(stats['hi']<0 and stats['closer']>len(data)/2, 'No consistent gain in '+name)
    return stats


def additional(out, name, first, primary):
    rows = index(out/(name+'.tsv'))
    ensure(set(rows)==CHANGED|{CONTROL}, 'Missing render pairs')
    for k,r in rows.items():
        ensure(int(r['start'])==first and int(r['direct_styles'])==104 and
               r['audio_status']==primary[k]['audio_status'] and
               r['test_artists']==primary[k]['acoustic_test'] and
               r['train_artists']==primary[k]['acoustic_train'], 'Changed reference group')
        for side in ('base','app'):
            values=[float(r[field+side]) for field in ('first_','second_')]
            ensure(all(math.isfinite(x) and x>=0 for x in values) and math.isclose(fmean(values),float(r[side]),abs_tol=1e-6)
                   and 1<=int(r['rank_'+side])<=104, 'Invalid paired measurement')
        ensure(all(math.isfinite(float(r['delta_'+axis])) for axis in
                   ('spectrum','production','rhythm','tonality')), 'Nonfinite audio statistic')
        if k==CONTROL:
            ensure(all(r[f+'app']==r[f+'base'] for f in ('','first_','second_','rank_'))
                   and all(float(v)==0 for j,v in r.items() if j.startswith('delta_')),
                   'Control audio differs')
    result = distance(rows,name,'base','app')
    result['both_pairs'] = sum(all(float(r[p+'_app'])<float(r[p+'_base']) for p in ('first','second'))
                               for r in rows.values())
    result['rank'] = paired([rows[k] for k in sorted(CHANGED)], name+'_rank','rank_base','rank_app')
    ensure(result['rank']['delta']<0, 'Worse mean profile rank')
    return result


def catalogue(out):
    old = index(OLD/'calibration.tsv')
    ranks = index(out/'association/styles.tsv')
    tempo = index(out/'tempo/tempo.tsv')
    timbre = index(out/'timbre/timbre.tsv')
    pairs = index(out/'pairs.tsv')
    checks = index(out/'check.tsv')
    output = io.StringIO()
    writer = csv.writer(output, delimiter='\t', lineterminator='\n')
    writer.writerow(['styl','kód','skupina','změna','přímí_interpreti_zvuk_test','partitura_1.22','partitura_1.23',
                     'vzdálenost_1.22','vzdálenost_1.23','mez_p95','pořadí_1.22','pořadí_1.23','nejbližší_jiný_styl',
                     'další_4_před','další_4_po','kontrola_4_před','kontrola_4_po','medián_BPM','medián_BPM_interpretů',
                     'akustické_zdroje_podíl_tónů','podklad'])
    for k,r in index(out/'calibration.tsv').items():
        a,b,t = old[k],ranks[k],tempo[k]
        yes = b['status']=='direct'
        writer.writerow([r['name'],k,b['family'],int(k in CHANGED),r['acoustic_test'] if yes else '',
                         a['score_new'],r['score_new'],a['relative_new'],r['relative_new'],r['relative_p95'],
                         b['base_all_rank'],b['candidate_all_rank'],b['candidate_all_nearest_other'],
                         *[data.get(k,{}).get(v,'') for data in (pairs,checks) for v in ('base','app')],
                         t['pooled_new_bpm_p50'],t['reference_bpm_p50'] if t['kind']=='direct' else '',
                         round(float(timbre[k]['new_acoustic_source_share']),6),
                         r['audio_status'] if yes else 'jen tempo a obsazení' if t['kind']=='direct' else 'nepřímý'])
    return output.getvalue()


def retrieval(out, direct):
    placements = index(out/'association/styles.tsv')
    archived = index(OLD/'association/styles.tsv')
    ensure(set(archived)==set(placements)==set(index(TRAITS)) and
           {k for k,r in placements.items() if r['status']=='direct'}==direct,
           'Inconsistent profile coverage')
    result = {}
    for mode in ('all','family'):
        for k in sorted(direct):
            row = placements[k]
            n = len(direct) if mode=='all' else sum(placements[j]['family']==row['family'] for j in direct)
            ensure(int(row[mode+'_n'])==n and n>1, 'Wrong peer group')
            for v in ('base','candidate'):
                prefix = v+'_'+mode+'_'
                rank = float(row[prefix+'rank'])
                ensure(1<=rank<=n and abs(float(row[prefix+'fraction_beaten'])-(1-(rank-1)/(n-1)))<=5.1e-8,
                       'Invalid rank')
                if v=='base' or k not in CHANGED:
                    ensure(row[prefix+'rank']==archived[k]['candidate_'+mode+'_rank'], 'Baseline rank mismatch')
        comparison = {}
        for v in ('base','candidate'):
            ranks = [float(placements[k][v+'_'+mode+'_rank']) for k in sorted(direct)]
            fractions = [float(placements[k][v+'_'+mode+'_fraction_beaten']) for k in sorted(direct)]
            comparison[v] = dict(median_rank=median(ranks), first=ranks.count(1),
                                 ahead_of_most=sum(x>.5 for x in fractions), fraction=round(fmean(fractions),7))
        ensure(comparison['candidate']['fraction']>comparison['base']['fraction'] and
               comparison['candidate']['ahead_of_most']>len(direct)/2, 'Regression in '+mode+' ranks')
        result[mode] = comparison
    return result


def identities(out):
    rows = list(read(out/'paired.tsv'))
    instruments = list(read(out/'instruments.tsv'))
    styles = CHANGED | {CONTROL}
    ensure({r['style'] for r in rows}=={r['style'] for r in instruments}==styles,
           'Missing performance group')
    for k in sorted(styles):
        entries = [r for r in rows if r['style']==k]
        ensure(len({r['metric'] for r in entries})==len(entries)==11, 'Incomplete performance records')
        for r in entries:
            count = int(r['pairs'])
            ensure(count==sum(int(r[x]) for x in ('lower','equal','higher')) and 0<=count<=128,
                   'Invalid direction counts')
            if r['metric'].startswith('bars_'):
                ensure(count==128, 'Missing performance signatures')
            if count:
                diff = float(r['trial_pct'])-float(r['base_pct'])
                ensure(abs(diff-float(r['delta_pp']))<.00016 and (k!=CONTROL or diff==0),
                       'Performance metric mismatch')
    for r in instruments:
        ensure(int(r['songs'])==128 and all(0<=int(r[v+'_songs'])<=min(128,int(r[v+'_notes']))
               for v in ('base','trial')), 'Invalid instrumentation counts')
        if r['style']==CONTROL:
            ensure(r['base_notes']==r['trial_notes'] and r['base_songs']==r['trial_songs'],
                   'Changed control instruments')
    return len(styles)*128


def measurements(out):
    """Same 18 styles and seeds in the two runs, with 1.22 fixed."""
    for batch in ('main', 'pairs', 'check'):
        if batch=='main':
            old, new = (index(p/'calibration.tsv') for p in (OLD, out))
            ranks = index(out/'association/styles.tsv')
            for k in sorted(CHANGED):
                yield batch, k, float(old[k]['relative_new']), float(new[k]['relative_new']), int(float(ranks[k]['candidate_all_rank']))
        else:
            data = index(out/(batch+'.tsv'))
            for k in sorted(CHANGED):
                r = data[k]
                yield batch, k, float(r['base']), float(r['app']), int(r['rank_app'])


def repetition(out, first=None):
    # Keep both observations even when only the last decimal changed.
    path = out/'repeat.tsv'
    if first is not None:
        with path.open('w', newline='') as stream:
            writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
            writer.writerow(('batch','style','base','first','repeat','first_rank','repeat_rank'))
            for a,b in zip(measurements(first), measurements(out), strict=True):
                ensure(a[:3]==b[:3], 'Different reference for repeated measurements')
                writer.writerow((*a[:4],b[3],a[4],b[4]))
    rows = list(read(path))
    shifts, moves = [], []
    for r, (name,k,base,score,rank) in zip(rows, measurements(out), strict=True):
        x, y = float(r['first']), int(r['first_rank'])
        ensure((r['batch'],r['style'],float(r['base']),float(r['repeat']),int(r['repeat_rank']))==
               (name,k,base,score,rank) and 1<=y<=104 and math.isfinite(x) and x>=0,
               'Mismatched repeat measurement')
        ensure((x<base)==(score<base), 'Unstable improvement for '+k)
        shifts.append(abs(score-x))
        moves.append(abs(rank-y))
    return dict(observations=len(rows), max_distance_delta=round(max(shifts),7), rank_changes=sum(bool(m) for m in moves))


def playback(out):
    mixes=list(read(out/'mixes.tsv'))
    ensure(len({r['mix'] for r in mixes})==len(mixes)==8 and all(
        r['seconds']=='52' and all(re.fullmatch('[a-f0-9]{64}',r[f+'_sha256']) for f in ('wav','events'))
        for r in mixes), 'Missing mix controls')
    rows=list(read(out/'cost.tsv'))
    keys={(k,str(975731+7919*i),v) for k in CHANGED for i in (24930,24931) for v in ('base','app')}
    ensure(len(rows)==len(keys) and {(r['style'],r['seed'],r['version']) for r in rows}==keys
           and all(0<float(r['play_cpu_s'])<64 and int(r['bank_bytes'])>0 for r in rows), 'Invalid CPU control')
    avg={v:round(fmean(float(r['play_cpu_s']) for r in rows if r['version']==v),6) for v in ('base','app')}
    ensure(avg['app']<=avg['base']*1.1, 'Review render CPU increase')
    return avg


def assessment(out, artifacts):
    primary = previous.table_checks(out, set(index(TRAITS)), artifacts)
    old = index(OLD/'calibration.tsv')
    manifest = json.loads((out/'calibration.json').read_text())['artifacts']
    before = json.loads((OLD/'calibration.json').read_text())['artifacts']
    inputs = json.loads((out/'score-inputs.json').read_text())
    ensure(all(manifest[k]==before[k] for k in ('measurement','old','old_renderer','reference'))
           and inputs['base_renderer']==before['new_renderer'] and inputs['app_renderer']==manifest['new_renderer'],
           'Different baseline or reference')
    direct={k for k in primary if primary[k]['relative_new']}
    ensure(len(direct)==104 and CHANGED < direct and set(primary)==set(old)
           and direct=={k for k in old if old[k]['relative_new']}, 'Different audio coverage')
    ensure(sum(float(primary[k]['relative_new'])<float(primary[k]['relative_old']) for k in direct)>75,
           'No cumulative majority closer to direct references')
    for k,row in primary.items():
        ensure(row['audio_status']==old[k]['audio_status'] and row['relative_p95']==old[k]['relative_p95'],
               'Different reference calibration')
        if k not in CHANGED:
            ensure(row['relative_new']==old[k]['relative_new'], 'Unexplained audio change')
        ensure(float(row['score_new'])>=float(old[k]['score_new'])-3, 'Structural loss for '+k)
        row['previous'] = old[k]['relative_new']
    tempo = index(out/'tempo/tempo.tsv')
    ensure(len(tempo)==150 and sum(r['kind']=='direct' for r in tempo.values())==147 and
           all((r['kind']=='direct')==bool(primary[k]['bpm_source']) and
               (r['kind']!='direct' or (r['source']==primary[k]['bpm_source'] and
                all(float(r['fresh_gap_'+v])==float(primary[k]['bpm_'+v]) for v in ('old','new'))))
               for k,r in tempo.items()), 'Tempo mismatch')
    return dict(unchanged_arrangements=arrangement(out), performance_pairs=identities(out),
                scores=batches(out,primary),
                association=previous.correlation(out/'association',direct), ranks=retrieval(out,direct),
                main=distance(primary,'main','previous','relative_new'),
                pairs=additional(out,'pairs',21600,primary), check=additional(out,'check',27400,primary),
                repeat=repetition(out), mean_cpu_seconds_per_64=playback(out))


def verify(out, record=False):
    path, card = out/'release.json', out/'katalog.tsv'
    if record:
        card.write_text(catalogue(out),encoding='utf-8')
    artifacts=snapshot(out)
    if not record:
        saved=json.loads(path.read_text())
        ensure(saved['artifacts']==artifacts, 'Stale engine, study or tools')
        ensure(card.read_text(encoding='utf-8')==catalogue(out),'Incorrect catalogue')
    current=dict(artifacts=artifacts,results=assessment(out,artifacts))
    if record:
        path.write_text(json.dumps(current,indent=2,allow_nan=False)+'\n')
    else:
        ensure(saved==current, 'Release statistics mismatch')
    return current['results']


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--record',action='store_true')
    parser.add_argument('--first',type=Path,help='first run, required when creating repeat.tsv')
    args=parser.parse_args()
    if args.first:
        if not args.record or args.first.resolve()==OUT:
            parser.error('--first needs --record and a separate results directory')
        repetition(OUT,args.first)
    print(json.dumps(verify(OUT,args.record),indent=2))

"""Aggregate offline blind responses. Never substitute automatic scores for listeners."""
import argparse
from collections import defaultdict
import csv
import json
from pathlib import Path
import math
import re
from statistics import fmean
from seal import build, check_registry, check_round, check_sources, fingerprints, valid_digest
from write_page import HERE, questions, study_key

FIELDS=('groove','tone','melody','production','players','form','separation')
WEIGHTS=(20,20,15,15,10,10,10)
BLOCK=8


def weighted(values):
    if len(values)!=7 or any(not 0<=x<=100 for x in values):
        raise ValueError('Seven ratings in [0,100] required')
    return sum(a*w for a,w in zip(values,WEIGHTS))/100


def wilson(success,n):
    if not n:
        return None
    if not 0 <= success <= n:
        raise ValueError('Invalid recognition count')
    z=1.959963984540054
    p=success/n
    centre=p+z*z/(2*n)
    radius=z*math.sqrt(p*(1-p)/n+z*z/(4*n*n))
    return [max(0.,(centre-radius)/(1+z*z/n)), min(1.,(centre+radius)/(1+z*z/n))]


def summarize(samples):
    if not samples:
        return None
    # Keep a guess in both recognition denominators even if the listener
    # closed the form after the reveal. Never replace missing scores by zero.
    by_source=defaultdict(lambda:[0,0,0]+[0]*len(FIELDS))
    for source,ok,ratings in samples:
        group=by_source[source]
        group[0]+=1
        group[1]+=int(ok)
        if ratings is not None:
            group[2]+=1
            for i,mark in enumerate(ratings,3):
                group[i]+=mark
    # Integer totals, sorted without exporting a seed, artist or listener ID.
    sources=sorted(by_source.values())
    count,correct,rated,*sums=map(sum,zip(*sources))
    means=[s/rated for s in sums] if rated else []
    balanced=[fmean(g[i]/g[2] for g in sources if g[2])
              for i in range(3,3+len(FIELDS))] if rated else []
    return dict(n=count,clips=len(sources),correct=correct,rated=rated,sources=sources,
                balanced_recognition=fmean(g[1]/g[0] for g in sources),
                balanced_ratings=dict(zip(FIELDS,balanced)),
                balanced_score=weighted(balanced) if rated else None,
                recognition=correct/count,interval=wilson(correct,count),
                ratings=dict(zip(FIELDS,means)),score=weighted(means) if rated else None)


def verdict(candidate,reference,base=None):
    if any(group and group['rated']!=group['n'] for group in (base,candidate,reference)):
        return 'incomplete_ratings'
    if not candidate:
        return 'no_votes'
    if candidate['score'] < 95 or min(candidate['ratings'].values()) < 85:
        return 'below_target'
    # A perfect result on one clip is a pilot, not genre validation.
    if not reference:
        return 'no_blind_reference'
    if reference['recognition'] >= .95 and candidate['recognition'] < .95:
        return 'below_recognition'
    if candidate['clips']<2 or reference['clips']<2:
        return 'single_example'
    if reference['recognition'] < .95:
        return 'check_reference_labels'
    if (candidate['balanced_score'] < 95 or min(candidate['balanced_ratings'].values()) < 85
            or min(candidate['balanced_recognition'],reference['balanced_recognition']) < .95):
        return 'unbalanced_examples'
    if min(candidate['interval'][0],reference['interval'][0]) < .95:
        return 'uncertain_recognition'
    return 'observed_target'


def load_studies(files,candidate=None):
    files=list(files)
    studies=[json.loads(path.read_text(encoding='utf-8')) for path in files]
    if not studies or any(not isinstance(s.get('builds'),dict) or s['builds']!=studies[0]['builds']
                          for s in studies):
        raise ValueError('Different instruments, builds or questionnaires')
    meta=studies[0]['builds']
    for key in ('base','candidate'):
        pair=meta.get(key)
        if not isinstance(pair,list) or len(pair)!=2 or not all(map(valid_digest,pair)):
            raise ValueError('Missing or invalid build fingerprints: '+key)
    if meta['base']==meta['candidate']:
        raise ValueError('Matched builds')
    if candidate is not None and build(candidate)!=meta['candidate']:
        raise ValueError('Different candidate build or bank')
    for key,digest in fingerprints().items():
        if meta.get(key)!=digest:
            raise ValueError('Mismatched study fingerprint: '+key)
    clips=[]
    for path,study in zip(files,studies):
        items=study['clips']
        check_round(items,study.get('round'))
        check_registry(path.parent,study)
        key=study_key(items)
        clips.extend(dict(item,study=key) for item in items)
    check_sources(clips)
    return clips


def read_answers(paths,trials=None):
    """Check each snapshot before combining overlapping, out-of-order exports."""
    if trials is None:
        trials=sum(bool(line.strip()) for line in (HERE/'groups.txt').read_text().splitlines())
    responses=[]
    for path in paths:
        rows=json.loads(path.read_text(encoding='utf-8'))
        if not isinstance(rows,list) or not 1<=len(rows)<=trials:
            raise ValueError('Expected one nonempty listener export')
        pending=False
        rated=0
        for position,row in enumerate(rows,1):
            if (not isinstance(row,dict) or row.get('position')!=position
                    or row.get('listener')!=rows[0].get('listener')):
                raise ValueError('Missing or unordered trial in listener export')
            if row.get('ratings') is None:
                pending=True
            elif pending:
                raise ValueError('Missing earlier rating in listener export')
            else:
                rated+=1
        # A previous block must be complete, and rating the current one is
        # possible only once all guesses (including the short last block) lock.
        first=(len(rows)-1)//BLOCK*BLOCK
        if rated<first or (len(rows)<min(first+BLOCK,trials) and rated>first):
            raise ValueError('Invalid block in listener export')
        responses.extend(rows)
    return responses


def evaluate(clips, labels, responses,first_block=False):
    survey=questions(clips,labels)
    registry={item['id']:item for item in clips}
    pools={k:item['pool'] for item in survey['items'] for k,_ in item['sounds']}
    trials=len({pool[0] for pool in pools.values()})
    seen,positions,studies={},{},{}
    for row in responses:
        if not isinstance(row,dict) or set(row)!={'study','listener','position','id','options','guess','ratings'}:
            raise ValueError('Invalid response fields')
        listener,uid,position=row['listener'],row['id'],row['position']
        if (not isinstance(listener,str) or not re.fullmatch('[0-9a-f]{32}',listener)
                or not isinstance(uid,str) or uid not in registry):
            raise ValueError('Unknown listener or clip')
        item=registry[uid]
        if (row['study']!=item['study'] or studies.setdefault(listener,row['study'])!=row['study']
                or type(position) is not int or not 1<=position<=trials
                or positions.setdefault((listener,position),uid)!=uid):
            raise ValueError('Conflicting questionnaire or trial position')
        ratings,chosen=row['ratings'],row['options']
        if (not isinstance(chosen,list) or len(chosen)!=4 or any(k not in pools[uid] for k in chosen)
                or len(set(chosen))!=4 or item['style'] not in chosen or row['guess'] not in chosen+['?']
                or (ratings is not None and (not isinstance(ratings,list)
                    or len(ratings)!=len(FIELDS) or any(type(x) is not int or not 0<=x<=100 for x in ratings)))):
            raise ValueError('Invalid response')
        key=listener,pools[uid][0]
        if key in seen:
            old=seen[key]
            if (dict(old,ratings=ratings)!=row
                    or (old['ratings'] is not None and ratings is not None and old['ratings']!=ratings)):
                raise ValueError('Conflicting response by one listener in the same pool')
            if ratings is None:
                continue  # never discard completed ratings when importing an earlier snapshot
        seen[key]=row

    votes=defaultdict(list)
    for row in seen.values():
        if first_block and row['position']>BLOCK:
            continue
        item=registry[row['id']]
        style=item['style']
        # A second export of a render with another random file name
        # remains the same composition. Count reference artists once.
        source=item['artist'] if item['group']=='reference' else item['seed']
        votes[style,item['group']].append((source,row['guess']==style,row['ratings']))
    result={}
    for label in labels:
        k=label['style']
        groups={group:summarize(votes[k,group]) for group in ('base','candidate','reference')}
        result[k]=dict(**groups,status=verdict(**groups))
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--clips',nargs='+',type=Path,required=True,help='Sealed private.json files')
    p.add_argument('--candidate',type=Path,help='Verify the local generator and bank against the study')
    p.add_argument('--answers',nargs='*',type=Path,default=[])
    p.add_argument('--first-block',action='store_true',help='Only the first eight answers per listener')
    p.add_argument('--out',type=Path,required=True)
    a=p.parse_args()
    with (HERE.parent/'traits.tsv').open() as f:
        labels=list(csv.DictReader(f,delimiter='\t'))
    result=evaluate(load_studies(a.clips,a.candidate),labels,read_answers(a.answers),a.first_block)
    a.out.write_text(json.dumps(result,indent=2,allow_nan=False)+'\n')
    print('Styles with any candidate responses:',sum(bool(r['candidate']) for r in result.values()))
    print('Observed targets:',sum(r['status']=='observed_target' for r in result.values()))

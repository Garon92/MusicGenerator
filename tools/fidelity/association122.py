"""Offline cross-style associations and retrieval against disjoint test artists.

Only direct, adequately sampled labels enter either side of the comparisons.
The two audio renders of a style are one profile, not two independent votes.
Artist splits have been reused in development. These measures track genre association
in the instrumentals and cannot estimate listener recognition.
"""
import argparse
from collections import Counter
import json
from pathlib import Path

import numpy as np
from calibration import check_renders
from inputs import fileset
from measure import save
from references import AUDIO, LABELS, columns, energy, read_generated, read_samples, stable_acoustic
from report import index

SCALARS = tuple(k for k in AUDIO if k not in ('pulse','tempo'))
FEATURES = (*SCALARS,'tempo_sin','tempo_cos')
WEIGHTS = np.array([1.]*len(SCALARS)+[.5,.5])
SEEDS = tuple(str(975731+7919*i) for i in (410,411))
DRAWS, RNG_SEED = 999, 312201


def describe(rows):
    """Median by descriptor. Mean unit vector for tempo, invariant to BPM doubling."""
    x = columns(rows,(*SCALARS,'tempo'))
    phase = 2*np.pi*np.log2(x[:,-1])
    return np.r_[np.median(x[:,:-1],axis=0), np.sin(phase).mean(), np.cos(phase).mean()]


def ranks(x):
    """Centered, unit-length column ranks, with average ranks for ties."""
    if not np.isfinite(x).all():
        raise ValueError('Non-finite profile')
    result = np.empty(x.shape,float)
    for i,values in enumerate(x.T):
        _,groups,n = np.unique(values,return_inverse=True,return_counts=True)
        if len(n)<2:
            raise ValueError('Constant profile column, undefined Spearman correlation')
        centered = (np.cumsum(n)-.5*n)[groups] - .5*len(values)
        result[:,i] = centered/np.linalg.norm(centered)
    return result


def permutations(families, within, draws=DRAWS):
    """Row zero is always the observed assignment. Shuffle whole profiles jointly."""
    rng = np.random.default_rng(RNG_SEED)
    ids = np.arange(len(families))
    groups = [np.flatnonzero(families==f) for f in np.unique(families)] if within else [ids]
    order = np.tile(ids,(draws+1,1))
    for group in groups:
        order[1:,group] = rng.permuted(order[1:,group],axis=1)
    return order


def correlations(profiles, families):
    """One Spearman rho per coordinate. Both tempo coordinates jointly count once."""
    reference = ranks(profiles['test'])
    versions = {k:ranks(profiles[k]) for k in ('base','candidate')}
    observed = {k:(reference*r).sum(axis=0) for k,r in versions.items()}
    features = [dict(feature=field,weight=w,base=round(a,7),candidate=round(b,7),delta=round(b-a,7))
                for field,w,a,b in zip(FEATURES,WEIGHTS,observed['base'],observed['candidate'])]
    # Only the pre-specified average is tested. Hold labels, weights, artist
    # profiles and permutations fixed between versions. One-sided upper tail.
    rows = []
    for within in (False,True):
        order = permutations(families,within)
        shuffled = reference[order]
        for k,r in versions.items():
            rho = np.einsum('sij,ij->sj',shuffled,r)
            averages = np.average(rho,axis=1,weights=WEIGHTS)
            actual,null = averages[0],averages[1:]
            rows.append(dict(shuffle='family' if within else 'global',version=k,
                             mean_rho=round(float(actual),7),null_mean=round(float(null.mean()),7),
                             null_p025=round(float(np.quantile(null,.025)),7),
                             null_p975=round(float(np.quantile(null,.975)),7),
                             p_upper=(1+int((null>=actual-1e-12).sum()))/(1+len(null))))
    return features,rows


def placement(costs,style,peers):
    """Rank one is closest. A tied rival contributes half to each side."""
    wrong = [k for k in peers if k!=style]
    if not wrong:
        return '', '', ''
    own = costs[style]
    ahead = sum((costs[k]<own)+.5*(costs[k]==own) for k in wrong)
    return 1+ahead,round(1-ahead/len(wrong),7),min(wrong,key=costs.get)


def coverage(labels,samples,counts):
    if set(labels)!=set(counts) or not set(samples)<=set(labels):
        raise ValueError('Unexpected label set')
    rows = []
    for k,label in labels.items():
        n,m = (len(samples.get(k,{}).get(split,[])) for split in ('train','test'))
        if (n,m)!=tuple(int(counts[k]['acoustic_'+s]) for s in ('train','test')):
            raise ValueError('Mismatched reference counts for '+k)
        if label['proxy'] in ('both','recording'):
            reason = 'proxy'
        elif not n+m:
            reason = 'missing'
        elif n<6 or m<4:
            reason = 'insufficient'
        else:
            reason = 'direct'
        rows.append(dict(style=k,family=label['family'],status=reason,train=n,test=m))
    return rows


def retrieve(rows,groups,ids):
    """Energy distance with the existing acoustic transform fitted on direct train only."""
    project = stable_acoustic([r for k in ids for r in groups['train'][k]])
    targets = {k:project(groups['test'][k]) for k in ids}
    families = {r['style']:r['family'] for r in rows}
    for r in rows:
        k = r['style']
        if k not in targets:
            continue
        peers = [s for s in ids if families[s]==families[k]]
        r.update(all_n=len(ids),family_n=len(peers))
        for version in ('base','candidate'):
            pair = project(groups[version][k])
            costs = {s:float(energy(pair,t)) for s,t in targets.items()}
            r[version+'_distance'] = round(costs[k],7)
            for name,subset in [('all',ids),('family',peers)]:
                prefix = version+'_'+name+'_'
                a,b,c = placement(costs,k,subset)
                r.update({prefix+'rank':a,prefix+'fraction_beaten':b,prefix+'nearest_other':c})
    # Keep explicit blank columns even when the first label has no references.
    fields = dict.fromkeys((key for r in rows for key in r),'')
    fields['status']=fields.pop('status')
    return [{**fields,**r} for r in rows]


def render_data(folder,labels):
    check_renders(folder,labels)
    _,audio = read_generated(folder)
    if set(audio)!=set(labels) or any(set(a)!=set(SEEDS) for a in audio.values()):
        raise ValueError('Unpaired audio observations')
    data = {k:[a[s] for s in SEEDS] for k,a in audio.items()}
    for pair in data.values():
        columns(pair,(*SCALARS,'tempo'))
    digest = fileset(folder,[folder/'probe.tsv',*(folder/'audio').glob('*.json')])
    return data,digest


def run(root,version,out):
    if version in ('base','','..') or Path(version).name!=version:
        raise ValueError('Expected a candidate name distinct from base')
    labels,ref = index(LABELS),root/'ref'
    samples = read_samples(ref,'acoustic',set())
    rows = coverage(labels,samples,index(ref/'counts.tsv'))
    ids = [r['style'] for r in rows if r['status']=='direct']
    families = np.array([labels[k]['family'] for k in ids])
    groups = {s:{k:samples[k][s] for k in ids} for s in ('test','train')}
    hashes = dict(labels=fileset(LABELS.parent,[LABELS]),
                  reference=fileset(ref,[ref/'acoustic.tsv',ref/'counts.tsv']))
    for k,name in [('base','base'),('candidate',version)]:
        groups[k],hashes[k] = render_data(root/(name+'-fresh'),labels)
    profiles = {s:np.vstack([describe(groups[s][k]) for k in ids]) for s in ('test','base','candidate')}
    features,controls = correlations(profiles,families)
    placements = retrieve(rows,groups,ids)
    values = [dict(style=k,source=s,**dict(zip(FEATURES,vector)))
              for s,matrix in profiles.items() for k,vector in zip(ids,matrix)]
    summary = dict(candidate=version,coverage=dict(Counter(r['status'] for r in rows)),
                   families=len(set(families)),artists={s:sum(len(groups[s][k]) for k in ids)
                                                       for s in ('train','test')},
                   audio_seeds=SEEDS,excluded=['pulse'],shuffle_seed=RNG_SEED,draws=DRAWS,
                   inputs=hashes,retrieval={})
    for subset in ('all','family'):
        valid = [r for r in placements if r[subset+'_n'] and r[subset+'_n']>1]
        stats = summary['retrieval'][subset] = dict(styles=len(valid))
        if valid:
            for name in ('base','candidate'):
                field = name+'_'+subset+'_'
                stats[name] = dict(median_rank=float(np.median([r[field+'rank'] for r in valid])),
                                   mean_fraction_beaten=round(float(np.mean([r[field+'fraction_beaten'] for r in valid])),7))
            diff = [r['base_'+subset+'_rank']-r['candidate_'+subset+'_rank'] for r in valid]
            stats.update(better=sum(x>0 for x in diff),worse=sum(x<0 for x in diff),same=diff.count(0))
    out.mkdir(parents=True,exist_ok=True)
    for name,data in [('features',features),('permutations',controls),('styles',placements),('profiles',values)]:
        save(out/(name+'.tsv'),data)
    (out/'summary.json').write_text(json.dumps(summary,indent=2,allow_nan=False)+'\n')
    print(summary['coverage'],summary['retrieval'])
    for row in controls:
        print(*row.values())


if __name__=='__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root',required=True,type=Path)
    p.add_argument('--version',default='app')
    p.add_argument('--out',required=True,type=Path)
    run(**vars(p.parse_args()))

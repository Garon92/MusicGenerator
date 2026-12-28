"""Diagnostic proxies from a fully played score. No genre ID, patch ID or BPM in the classifier."""
import argparse
import csv
from itertools import groupby
from pathlib import Path
import numpy as np


def read(path):
    with open(path, encoding='utf-8-sig') as file:
        yield from csv.DictReader(file, delimiter='\t')


def save(path, rows):
    with open(path, 'w', encoding='utf-8') as file:
        w = csv.DictWriter(file, fieldnames=rows[0], delimiter='\t', lineterminator='\n')
        w.writeheader()
        w.writerows(rows)


def clip(x):
    return min(1., max(0., x))


def one(rows, rule):
    # Compute one observation per song. Don't give a slow song with a long intro more votes.
    body = [r for r in rows if r['section'] not in 'ioe'] or rows
    main = [r for r in body if r['section'] in 'abds'] or body
    def value(key, parts=main):
        return sum(float(r[key]) for r in parts) / sum(int(r['bars']) for r in parts)
    def relative(a,b):
        return value(a) / max(.0001,value(b))
    floor, off, back, drums = (value(k) for k in ('floor','offkick','backbeat','drumBars'))
    lead, pad, bass, together, dense, clash = (value(k) for k in ('lead','pad','bass','leadPad','dense','clash'))
    # A relative, symbolic activity measure. Velocity is not sound pressure.
    def activity(r):
        return (float(r['weight']) + .12*float(r['voices'])) / int(r['bars'])
    activity_by_section = [activity(r) for r in body]
    contrast = 1 - min(activity_by_section)/max(.001,max(activity_by_section))
    peaks = [r for r in body if r['section'] in 'bd']
    trough = [r for r in body if r['section'] in 'akcp']
    lift = 1 - value('weight',trough)/max(.001,value('weight',peaks)) if peaks and trough else 0
    changes = value('voiceChanges',body)
    space = 1-value('lead',body)
    breaks = [r for r in body if r['section']=='k']
    breakLead = value('lead',breaks) if breaks else 0
    solo = [r for r in body if r['section']=='s']
    # Soft ranges are hypotheses about one instrumental interpretation, not a population norm.
    beat = rule['groove']
    if beat=='floor':
        groove=clip(floor/.8)
    elif beat=='backbeat':
        groove=clip(back/.68)
    elif beat=='broken':
        groove=clip(drums/.8)*clip((1-floor)/.68)*(.6+.4*clip((off+back)/.65))
    elif beat=='none':
        groove=1-clip(drums-.15)
    elif beat=='pulse':
        groove=clip((drums+bass+value('firstBeat'))/1.35)
    else:
        groove=clip((bass+value('firstBeat')+drums)/1.2)
    arc = rule['arc']
    if arc in ('chorus','build'):
        shape=.65*clip(lift/.32)+.35*clip(contrast/.42)
    elif arc=='continuous':
        shape=.5*clip(changes/.28)+.5*clip(contrast/.22)
    elif arc=='soloist':
        shape=.5*clip(lead/.65)+.5*clip((changes+contrast)/.48)
    else:
        shape=.7*clip(contrast/.4)+.3*clip(changes/.28)
    melody=rule['lead']
    if melody=='sparse':
        focus=.7*clip(space/.46)+.3*(1-breakLead if breaks else clip(space/.35))
    elif melody=='motif':
        focus=.7*clip(lead/.5)+.3*clip((space+changes)/.32)
    else:
        focus=.8*clip(lead/.72)+.2*clip((space+changes)/.30)
    # Penalties concern obstructions rather than the mere presence of a patch.
    bed = rule['pad']
    wash = clip((together-.16)/.65) if bed=='avoid' else 0
    crowded = clip((dense-.12)/.65) if bed!='bed' else 0
    rub = clip(clash/.075)
    constant = clip((.2-changes)/.2) if melody not in ('solo','sparse') and arc!='continuous' else 0
    clean = 1 - .30*wash - .30*crowded - .25*rub - .15*constant
    core = .4*groove+.35*shape+.25*focus
    return dict(groove=groove, shape=shape, focus=focus, core=core, clean=clean, wash=wash, crowded=crowded,
                rub=rub, constant=constant, lead=lead, space=space, pad=pad, bass=bass, changes=changes,
                contrast=contrast,lift=lift,breakLead=breakLead,back=back,floor=floor,off=off,drums=drums,
                accent=value('answer'), notes=value('leadNotes'),sync=relative('syncBass','attacksBass'),
                harmony=value('chords'), hats=value('kit'), soft=relative('soft','kit'), leaps=relative('leaps','steps'),
                lengths=relative('longLead','leadNotes'),fx=value('fx',rows),solo=sum(int(r['bars']) for r in solo),
                attacks=value('attacks'), seconds=sum(float(r['seconds']) for r in rows))


# Deliberately omit the criteria, tempo, form letters, file and instrument IDs.
DESCRIPTORS='lead bass changes contrast back floor off drums accent notes sync harmony hats soft leaps lengths attacks'.split()
REASONS={'groove':'rytmická opora','shape':'kontrast částí','focus':'prostor pro hlavní part',
         'wash':'plocha přes melodii','crowded':'přeplněný doprovod','rub':'souběžné půltóny',
         'constant':'neměnné obsazení','separation':'záměna se sousedem'}


def diagnose(path, rules, count):
    tracks = {k:{} for k in rules}
    for (style,seed),group in groupby(read(path),key=lambda r:(r['style'],int(r['seed']))):
        assert seed not in tracks[style]
        tracks[style][seed]=one(list(group),rules[style])
    seeds=sorted(next(iter(tracks.values())))
    assert len(seeds)==count and all(sorted(p)==seeds for p in tracks.values())
    mat={k:np.asarray([[p[s][d] for d in DESCRIPTORS] for s in seeds]) for k,p in tracks.items()}
    holdout=np.arange(count)%5==4
    train=np.vstack([m[~holdout] for m in mat.values()])
    scale=np.maximum(np.std(train,axis=0),.001)
    means={k:m[~holdout].mean(axis=0)/scale for k,m in mat.items()}
    table=[]
    for k,m in mat.items():
        rule=rules[k]
        other=rule['neighbor']
        # Balanced pair accuracy and continuous margin against the same neighbour on independent seeds.
        def relative(a,b):
            sample=mat[a][holdout]/scale
            right=np.linalg.norm(sample-means[a],axis=1)
            wrong=np.linalg.norm(sample-means[b],axis=1)
            return (wrong-right)/np.maximum(.00001,right+wrong)
        dif=np.concatenate([relative(k,other),relative(other,k)])
        separation=float(np.mean((1+dif)*.5))
        acc=float(np.mean((np.sign(dif)+1)*.5))
        avg={d:sum(s[d] for s in tracks[k].values())/count for d in tracks[k][seeds[0]]}
        # Renormalise 30/20/15 only for this diagnostic. Never fill a missing real-world audio score.
        proxy=(30*avg['core']+20*separation+15*avg['clean'])/65*100
        losses=dict(groove=12*(1-avg['groove']),shape=10.5*(1-avg['shape']),focus=7.5*(1-avg['focus']),
                    wash=4.5*avg['wash'],crowded=4.5*avg['crowded'],rub=3.75*avg['rub'],
                    constant=2.25*avg['constant'],separation=20*max(0,.68-separation))
        worst=sorted(losses,key=losses.get,reverse=True)
        reason=', '.join(REASONS[x] for x in worst[:2] if losses[x]>.3) or 'prověřit poslechem'
        table.append(dict(style=k,name=rule['name'],neighbor=other,proxy=round(proxy,4),reason=reason,
                          separation=round(separation,5),acc=round(acc,5),**{d:round(v,5) for d,v in avg.items()}))
    table.sort(key=lambda r:r['proxy'])
    return table,tracks


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('folder',type=Path)
    p.add_argument('--count',type=int,default=100)
    args=p.parse_args()
    rules={r['style']:r for r in read(Path(__file__).with_name('traits.tsv'))}
    table,tracks=diagnose(args.folder/'probe.tsv',rules,args.count)
    save(args.folder/'rank.tsv',table)
    save(args.folder/'songs.tsv',[dict(style=k,seed=s,**v) for k,t in tracks.items() for s,v in t.items()])
    print(len(table),'styles',sum(map(len,tracks.values())),'songs')
    print('mean',np.mean([r['proxy'] for r in table]),'bottom 38',np.mean([r['proxy'] for r in table[:38]]))
    for r in table[:22]: print(r['name'],r['proxy'],r['reason'])

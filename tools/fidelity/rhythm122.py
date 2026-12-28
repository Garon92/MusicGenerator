"""Audit drum accents independently of frame BPM. Identical songs as sections.cpp."""
import csv
from collections import defaultdict
from pathlib import Path
from statistics import fmean
import sys
from report import TRAITS,index,read

def collect(path, folder):
    songs=defaultdict(list)
    for row in read(path):
        k=row.pop('style')
        songs[k].append({name:int(x) for name,x in row.items()})
    rank=index(folder/'rank.tsv')
    if set(songs)!={k for k,r in index(TRAITS).items() if r['groove']=='backbeat'}|{'metalcore','dnb','jungle'}:
        raise ValueError('Missing styles')
    result={}
    for k,data in songs.items():
        if [r['seed'] for r in data]!=[975731+i*7919 for i in range(100)]:
            raise ValueError('Different starting points')
        def rate(key,group,den='bars'):
            data=[r[key]/r[den] for r in group if r[den]]
            return round(100*fmean(data),3) if data else None
        four=[r for r in data if r['metre']==4]
        six=[r for r in data if r['metre']==6]
        legacy=rate('legacy',data)
        if abs(legacy-100*float(rank[k]['back']))>.0011:
            raise ValueError(f'Legacy measurement mismatch for {k}')
        result[k]=dict(legacy=legacy,four_n=len(four),six_n=len(six),both=rate('double',four),
                       half=rate('half',four),four_legacy=rate('legacy',four),
                       six_legacy=rate('legacy',six),six_second=rate('compound',six),
                       patterns=round(fmean(r['unique'] for r in four),2) if four else None,
                       change=rate('switches',four,'transitions'))
    return result

if __name__=='__main__':
    root,out=map(Path,sys.argv[1:])
    before,after=[collect(root/(name+'-metre.tsv'),root/name) for name in ('base','rc')]
    rows=[dict(style=k,**{field+'_'+label:value for label,source in [('121',before),('122',after)]
                         for field,value in source[k].items()}) for k in sorted(after)]
    with out.open('w') as f:
        writer=csv.DictWriter(f,fieldnames=rows[0],delimiter='\t',lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    for k in ('symphonicmetal','folkrock','metalcore','jungle','dnb'):
        print(k,after[k])

#!/usr/bin/env python3
"""Z kořene projektu spusťte tento soubor s argumenty PŮVODNÍ NOVÁ NOVÝ_VÝSTUP."""
import argparse
import csv
import hashlib
import itertools
import os
from pathlib import Path
from statistics import mean
import subprocess
import sys
sys.dont_write_bytecode = True
TOOLS = Path("tools/fidelity").resolve()
sys.path.insert(0,str(TOOLS))
import blend122 as audit

STYLES = ("dnb","garage","chiptune","videogamemusic","punk","ragtime","flamenco")
PIANO = ("piano","pop")
SEEDS = tuple(80133107 + i*139 for i in range(1,13))
def require(valid,message):
    if not valid:
        raise ValueError(message)

def sha(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for buf in iter(lambda: f.read(1024*1024),b""): h.update(buf)
    return h.hexdigest()

def bank(build):
    return build / "app/src/main/assets/bank"

def fingerprint(builds):
    rows = []
    def add(key,p):
        rows.append(dict(file=key,sha256=sha(p)))
    for name in ("blend122.cpp","blend122.py","traits.tsv"):
        add("tools/fidelity/"+name,TOOLS/name)
    for version,src in builds.items():
        required=[src/"libengine.a",src/"mgen",src/"engine/tools/mgen.cpp"]
        banks=sorted(bank(src).glob("*.mgi"))
        headers=sorted((src/"engine/src").glob("*.h"))
        require(banks and headers,"Sestavení vyžaduje banku a hlavičky engine/src")
        for p in required+banks+headers:
            add(version+"/"+str(p.relative_to(src)),p)
    return rows

def produce(builds,out):
    os.environ["TMPDIR"]=str(out)
    versions=fingerprint(builds)
    audit.write(out/"versions.tsv",versions)
    with (TOOLS/"traits.tsv").open() as f:
        catalog={r["style"] for r in csv.DictReader(f,delimiter="\t")}
    expected={frozenset(k) for k in itertools.combinations(catalog,2)}
    require(len(catalog)==150 and set(STYLES)<=catalog,"Neočekávaný katalog")
    scans=[]
    for name,src in builds.items():
        print("Celý katalog",name,flush=True)
        exe=out/f"blend-{name}"
        subprocess.run([os.environ.get("CXX","c++"),"-std=c++20","-O3","-pthread","-I",src/"engine/src",
                        TOOLS/"blend122.cpp",src/"libengine.a","-o",exe],check=True)
        subprocess.run([exe,"--self-test"],check=True)
        path=out/f"blend-{name}.tsv"
        with path.open("w") as f: subprocess.run([exe],stdout=f,check=True)
        data=audit.load(path)
        require(len(data)==11175 and {frozenset(k) for k in data}==expected,"Neúplný katalog")
        scans.append(data)
    old,new=scans
    require(list(old)==list(new) and PIANO in old,"Nesouhlasí pořadí")
    select=[k for k in old if set(STYLES).intersection(k)]
    require(len(select)==1022,"Nečekaný počet dotčených dvojic")
    request="".join(f"{a} {b}\n" for a,b in select+[PIANO])
    (out/"focus.txt").write_text(request)
    for name in builds:
        print("Dvanáct opakování",name,flush=True)
        with (out/f"focus-{name}.tsv").open("w") as f:
            subprocess.run([out/f"blend-{name}","--repeat"],input=request,text=True,stdout=f,check=True)
    records=[]
    for name,src in builds.items():
        print("Klavír s popem",name,flush=True)
        events=out/f"piano-{name}.tsv"
        harmony=out/f"chords-{name}.tsv"
        wave=out/f"piano-{name}.wav"
        # Run the same renderer with one bank loader in both builds.
        loader='Engine e(read, sr, a.count("seed") ? std::stoull(a["seed"]) : 1, 6);'
        source=(src/"engine/tools/mgen.cpp").read_text()
        require(source.count(loader)==1,"Neznámý počet načítacích vláken")
        local=out/f"mgen-{name}.cpp"
        local.write_text(source.replace(loader,loader.replace(", 6);",", 1);")))
        binary=out/f"mgen-{name}"
        subprocess.run([os.environ.get("CXX","c++"),"-std=c++20","-O3","-pthread","-I",src/"engine/src",
                        "-I",src/"engine/tools",local,src/"libengine.a","-o",binary],check=True)
        command=[binary,"--styles","piano:0.5,pop:0.5","--sec","300","--sr","48000",
                 "--seed",str(old[PIANO]["seed"]),"--bank",bank(src),"--events",events,
                 "--chords",harmony,"--out",wave,"--v","1"]
        with (out/f"piano-{name}.log").open("w") as f:
            subprocess.run(command,stdout=f,stderr=f,check=True)
        require(wave.stat().st_size==300*48000*4+44,"Neúplný zvuk")
        records.append(dict(version=name,events=sha(events),harmony=sha(harmony),audio=sha(wave)))
    audit.write(out/"audio.tsv",records)
    if records[0]["audio"]==records[1]["audio"]:
        for name in builds: (out/f"piano-{name}.wav").unlink()
    require(fingerprint(builds)==versions,"Během měření se změnily vstupy")
    print("Hotovo",flush=True)

OLD, NEW = "rc2", "rc3"

def main():
    global OLD, NEW
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline",type=Path)
    parser.add_argument("--version",type=int,default=3,choices=range(3,100))
    parser.add_argument("candidate",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--summarize",action="store_true",help="Použít již změřené soubory")
    args=parser.parse_args()
    OLD,NEW=f"rc{args.version-1}",f"rc{args.version}"
    builds={OLD:args.baseline.resolve(),NEW:args.candidate.resolve()}
    out=args.output.resolve()
    if not args.summarize:
        out.mkdir(parents=True,exist_ok=False)
        produce(builds,out)
    else:
        with (out/"versions.tsv").open() as stream:
            require(list(csv.DictReader(stream,delimiter="\t"))==fingerprint(builds),
                    "Otisky nástrojů či sestavení neodpovídají měření")
    summarize(out)


def repeat_data(file,expected):
    with file.open() as stream:
        raw=list(csv.DictReader(stream,delimiter="\t"))
    data={(r["a"],r["b"],int(r["seed"])):{k:int(v) for k,v in r.items() if k not in ("a","b")}
          for r in raw}
    require(len(raw)==len(data) and data.keys()==expected,"Nesouhlasí opakované dvojice")
    for p,r in data.items():
        require(0<=r["both"]<=min(r["barsA"],r["barsB"]) and
                0<max(r["barsA"],r["barsB"])<=r["body"] and
                r["barsA"]+r["barsB"]-r["both"]<=r["body"] and
                all(0<=r[k]<=r["overlap"] for k in ("edge","unison","low")) and
                0<=r["late"]<=r["kickBass"],f"Nesouhlasí počty u {p}")
        for side in "AB":
            require(min(r["all"+side],r["hits"+side])>=r["bars"+side] and
                    bool(r["roles"+side])==bool(r["bars"+side]),f"Neplatná účast hráče u {p}")
    return data

def shared(r):
    return 100*r["both"]/r["body"]

def small(r):
    return int(any(audit.small(r,s) for s in "AB"))

def stats(keys,old,new,name):
    overlap=[k for k in keys if old[k]["overlap"] and new[k]["overlap"]]
    result=dict(group=name,n=len(keys),changed=sum(old[k]!=new[k] for k in keys),
                matchedOverlap=len(overlap))
    for label,db in ((OLD,old),(NEW,new)):
        summary=audit.summary({k:db[k] for k in keys})
        summary["bothBars"]=sum(db[k]["both"] for k in keys)
        summary["pianoNotes"]=sum(db[k]["pianoLead"] for k in keys)
        for key in ("body","bothPlayers","bothMain","bothBars","pianoNotes","unknown","rare","small",
                    "sharedPct","overlap","overlapPairs","low","edge","unison","kickBass","late"):
            result[key+"_"+label]=round(summary[key],8)
        for key in ("low","edge","unison"):
            result[key+"Pct_"+label]=round(mean(100*db[k][key]/db[k]["overlap"] for k in overlap),8) if overlap else ""
    for metric,f in (("shared",shared),("small",small),("low",lambda r:r["low"]),("edge",lambda r:r["edge"])):
        changes=[f(new[k])-f(old[k]) for k in keys]
        result[metric+"Up"]=sum(x>0 for x in changes)
        result[metric+"Down"]=sum(x<0 for x in changes)
    return result

def by_pair(keys,old,new):
    groups={}
    for k in keys:
        groups.setdefault(k[:2],[]).append(k)
    for (a,b),ids in groups.items():
        result=dict(a=a,b=b,n=len(ids),seed=old[ids[0]]["seed"] if len(ids)==1 else "",
                    changed=sum(old[k]!=new[k] for k in ids))
        for key,f in (("sharedPct",shared),("small",small),("low",lambda r:r["low"]),
                      ("edge",lambda r:r["edge"]),("unison",lambda r:r["unison"]),
                      ("overlap",lambda r:r["overlap"])):
            combine=mean if key=="sharedPct" else sum
            v=combine(f(old[k]) for k in ids)
            w=combine(f(new[k]) for k in ids)
            result[key+"_"+OLD]=round(v,8)
            result[key+"_"+NEW]=round(w,8)
            result[key+"_delta"]=round(w-v,8)
        yield result

def summarize(out):
    old,new=(audit.load(out/f"blend-{label}.tsv") for label in (OLD,NEW))
    require(len(old)==11175 and old.keys()==new.keys() and
            all(r["seed"]==new[k]["seed"] for k,r in old.items()),"Neúplný první průchod")
    targets=[p for p in old if set(STYLES).intersection(p)]
    expected={(a,b,s) for a,b in targets+[PIANO] for s in SEEDS}
    require(len(targets)==1022 and len(expected)==12276,"Neúplný výběr")
    retry=[repeat_data(out/f"focus-{label}.tsv",expected) for label in (OLD,NEW)]
    rows=[]
    for run,x,y in (("scan",old,new),("repeat",*retry)):
        active=[k for k in x if set(STYLES).intersection(k[:2])]
        other=[k for k in x if not set(STYLES).intersection(k[:2])]
        groups={"all":list(x),"target":active,"other":other,"piano_pop":[k for k in x if k[:2]==PIANO]}
        for style in STYLES:
            groups[style]=[k for k in active if style in k[:2]]
        groups["game_unchanged_partners"]=[k for k in groups["videogamemusic"]
                                           if len(set(STYLES).intersection(k[:2]))==1]
        for label,keys in groups.items():
            rows.append(dict(run=run,**stats(keys,x,y,label)))
        pairs=list(by_pair(x,x,y))
        audit.write(out/f"pairs-{run}.tsv",pairs)
        if run=="scan":
            changed=[p for p in pairs if p["changed"] and not set(STYLES).intersection((p["a"],p["b"]))]
            count=sum(x[k]!=y[k] for k in other)
            require(len(changed)==count,"Nesouhlasí počet změn v ostatních dvojicích")
            if changed: audit.write(out/"other-changes.tsv",changed)
    # The historic tool names the columns 121 and 122. The present inputs
    # are consecutive release candidates, so name them unambiguously here.
    catalog=[{k.replace("_121","_"+OLD).replace("_122","_"+NEW):v for k,v in row.items()}
             for row in audit.per_style(old,new)]
    require(len(catalog)==150 and all(r["partners"]==149 for r in catalog),"Chybí partner")
    audit.write(out/"styles.tsv",catalog)
    audit.write(out/"summary.tsv",rows)
    tables(out,rows)
    for row in rows:
        if row["group"] in ("all","target","other","piano_pop"):
            print(row)

def tables(out,rows):
    lookup={(r["run"],r["group"]):r for r in rows}
    scan=lookup["scan","all"]
    repeat=lookup["repeat","target"]
    def num(value):
        if isinstance(value,int): return f"{value:,}".replace(","," ")
        return f"{value:.5f}".replace(".",",")+" %"
    def change(row,key):
        return num(row[key+"_"+OLD])+" → "+num(row[key+"_"+NEW])
    lines=["# Porovnání zápisu při stejném poměru žánrů","",
           "První průchod zahrnuje všech 11 175 dvojic. Ve druhém sloupci výsledků je 12 dalších zadání pro každou z 1 022 dvojic s alespoň jedním ze sedmi sledovaných žánrů. Samostatnou kontrolu klavíru s popem uvádíme níže.","",
           f"| Vlastnost | Všechny dvojice {OLD.upper()} → {NEW.upper()} | Další skladby {OLD.upper()} → {NEW.upper()} |","|---|---:|---:|"]
    for field,name in (("body","Takty hlavních částí"),("bothBars","Takty se vstupem obou stylů"),
                       ("bothMain","Skladby s oběma hráči v hlavních částech"),
                       ("small","Skladby s jedním stylem pod 10 % nástupů"),
                       ("sharedPct","Průměrný podíl společných taktů"),("overlap","Překryvy tónů hráčů od 125 ms"),
                       ("low","Těsné nízké souzvuky"),("lowPct","Průměrný podíl těsných nízkých souzvuků"),
                       ("edge","Půltónové souzvuky"),("edgePct","Průměrný podíl půltónů"),
                       ("unison","Shodné výšky"),("unisonPct","Průměrný podíl shodných výšek"),
                       ("kickBass","Společný vstup kopáku a basy"),("late","Z toho odstup přes 30 ms")):
        lines.append(f"| {name} | {change(scan,field)} | {change(repeat,field)} |")
    lines.extend(["",f"Podíly souzvuků jsou průměry přes skladby s překryvy v obou verzích. V prvním průchodu jich bylo {num(scan['matchedOverlap'])}, v opakování {num(repeat['matchedOverlap'])}. Počty zahrnují celou příslušnou sadu.","",
                  "## Sedm sledovaných stylů","",
                  "Každý styl má 149 partnerů v prvním průchodu a 1 788 skladeb v opakování. Změna znamená rozdíl alespoň v jednom z 20 měřených údajů. Páry dvou sledovaných stylů se objeví v obou řádcích, v souhrnu pouze jednou.","",
                  f"| Styl | Změny v prvním průchodu | Změny v opakování | Nízké intervaly v opakování {OLD.upper()} → {NEW.upper()} | Půltóny v opakování {OLD.upper()} → {NEW.upper()} |",
                  "|---|---:|---:|---:|---:|"])
    for genre,title in zip(STYLES,("Drum & bass","UK garage","Chiptune","Herní hudba","Punk","Ragtime","Flamenco")):
        a,b=lookup["scan",genre],lookup["repeat",genre]
        lines.append(f"| {title} | {num(a['changed'])} | {num(b['changed'])} | {change(b,'lowPct')} | {change(b,'edgePct')} |")
    a,b=lookup["scan","piano_pop"],lookup["repeat","piano_pop"]
    lines.extend(["","## Klavír s popem","",
                  f"Počet odlišných měření ze třinácti skladeb je {a['changed']+b['changed']}. Počet klavírních úhozů hlavní linky s popovou harmonií v první skladbě byl {change(a,'pianoNotes')}, ve dvanácti dalších dohromady {change(b,'pianoNotes')}.",""])
    (out/"overview.md").write_text("\n".join(lines),encoding="utf-8")

if __name__=="__main__":
    main()

"""One independent seed per unordered pair, at equal input weights."""
import argparse
import csv
import subprocess
from collections import defaultdict
from itertools import combinations
from pathlib import Path
from statistics import mean, median


def load(path):
    results = {}
    with path.open(encoding="utf-8", newline="") as file:
        for i, raw in enumerate(csv.DictReader(file, delimiter="\t")):
            key = raw.pop("a"), raw.pop("b")
            r = {name:int(value) for name, value in raw.items()}
            if r["seed"] != 49007001+97*i or key in results or r["body"]<=0:
                raise ValueError(f"{key} invalid seed or duplicate")
            if not (0 <= r["both"] <= min(r["barsA"], r["barsB"]) and
                    max(r["barsA"],r["barsB"])<=r["body"] and
                    r["barsA"]+r["barsB"]-r["both"]<=r["body"] and
                    all(0<=r[k]<=r["overlap"] for k in ("edge","unison","low")) and
                    0<=r["late"]<=r["kickBass"]):
                raise ValueError(f"{key} inconsistent counts")
            for side in "AB":
                if r["all"+side]<r["bars"+side] or r["hits"+side]<r["bars"+side] or (
                    bool(r["roles"+side])!=bool(r["bars"+side])):
                    raise ValueError(f"{key} inconsistent part ownership")
            results[key] = r
    return results


def write(path, rows):
    with path.open("w", encoding="utf-8", newline="") as out:
        writer=csv.DictWriter(out,fieldnames=rows[0].keys(),delimiter="\t",lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)


def rare(r, side):
    return r["bars"+side]*4 < r["body"]


def small(r, side):
    return r["hits"+side]*10 < r["hitsA"]+r["hitsB"]


def played(r):
    return r["allA"]>0 and r["allB"]>0


def summary(data):
    rows = list(data.values())
    result = dict(pairs=len(rows), body=sum(r["body"] for r in rows),
                  bothPlayers=sum(played(r) for r in rows),
                  bothMain=sum(min(r["barsA"],r["barsB"])>0 for r in rows),
                  popHarmonyPiano=sum(bool(r["pianoLead"]) for r in rows),
                  unknown=sum(r["unknown"] for r in rows),
                  rare=sum(any(rare(r,side) for side in "AB") for r in rows),
                  small=sum(any(small(r,side) for side in "AB") for r in rows),
                  sharedPct=mean(100*r["both"]/r["body"] for r in rows),
                  sharedMedian=median(100*r["both"]/r["body"] for r in rows))
    for key in ("overlap","low","edge","unison","kickBass","late"):
        result[key]=sum(r[key] for r in rows)
        result[key+"Pairs"]=sum(bool(r[key]) for r in rows)
    if result["overlapPairs"]:
        for key in ("low","edge","unison"):
            result[key+"Pct"]=mean(100*r[key]/r["overlap"] for r in rows if r["overlap"])
    return result


def detail(before, after):
    for (a,b), v in before.items():
        w=after[a,b]
        row=dict(a=a,b=b,seed=v["seed"])
        for name,value in v.items():
            if name=="seed": continue
            row[name+"_121"]=value
            row[name+"_122"]=w[name]
        yield row


def per_style(before, after):
    by_style=defaultdict(list)
    for (a,b),v in before.items():
        w=after[a,b]
        by_style[a].append(("A",v,w))
        by_style[b].append(("B",v,w))
    for style,obs in sorted(by_style.items()):
        row=dict(style=style,partners=len(obs))
        for i,label in [(1,"_121"),(2,"_122")]:
            rows=[(record[0],record[i]) for record in obs]
            row["missing"+label]=sum(r["all"+side]==0 for side,r in rows)
            row["missingBody"+label]=sum(r["bars"+side]==0 for side,r in rows)
            row["sparse"+label]=sum(rare(r,side) for side,r in rows)
            row["small"+label]=sum(small(r,side) for side,r in rows)
            row["ownBarsPct"+label]=round(mean(100*r["bars"+s]/r["body"] for s,r in rows),3)
            row["sharedBarsPct"+label]=round(mean(100*r["both"]/r["body"] for s,r in rows),3)
            row["ownHitsPct"+label]=round(mean(100*r["hits"+s]/(r["hitsA"]+r["hitsB"]) for s,r in rows),3)
            for key in ("overlap","edge","unison","low","kickBass","late"):
                row[key+label]=sum(r[key] for s,r in rows)
        yield row


def repeat_sparse(folder, before):
    # Select solely on the old version. Use different songs from the scan.
    # The solo piano arrangement intentionally has no separate pop player.
    selected=[(a,b) for (a,b),r in before.items() if {a,b}!={"piano","pop"} and
              (small(r,"A") or small(r,"B"))]
    request="".join(f"{a} {b}\n" for a,b in selected)
    expected={(a,b,80133107+139*i) for a,b in selected for i in range(1,13)}
    for suffix in ("base","final"):
        path=folder/f"repeat-{suffix}.tsv"
        with path.open("w",encoding="utf-8") as file:
            subprocess.run([str((folder/f"blend-{suffix}").resolve()),"--repeat"],
                           input=request,text=True,stdout=file,check=True)
        with path.open(encoding="utf-8") as file:
            rows=list(csv.DictReader(file,delimiter="\t"))
        data={(r["a"],r["b"],int(r["seed"])):{k:int(v) for k,v in r.items() if k not in ("a","b")}
              for r in rows}
        if data.keys()!=expected or len(data)!=len(rows):
            raise ValueError(f"{suffix}: incomplete repeated pairs")
        if data:
            print("Repeated",suffix,summary(data))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory",type=Path)
    parser.add_argument("--repeat",action="store_true",help="12 further seeds for sparse baseline pairs")
    args=parser.parse_args()
    folder=args.directory
    before=load(folder/"blend-base.tsv")
    after=load(folder/"blend-final.tsv")
    with Path(__file__).with_name("traits.tsv").open(encoding="utf-8") as file:
        styles={r["style"] for r in csv.DictReader(file,delimiter="\t")}
    expected={frozenset(pair) for pair in combinations(styles,2)}
    if (len(before)!=11175 or {frozenset(pair) for pair in before}!=expected or
        after.keys()!=before.keys() or any(v["seed"]!=after[k]["seed"] for k,v in before.items())):
        raise ValueError("Incomplete or unmatched 50:50 pairs")
    matched=[k for k in before if before[k]["overlap"] and after[k]["overlap"]]
    print("Matching pairs with pitched overlaps",len(matched))
    for key, rows in [("121",before),("122",after)]:
        print(key,summary(rows))
        print("Single owner", [(pair,r["pianoLead"]) for pair,r in rows.items() if not played(r)][:15])
        if matched:
            print("Matched means", {k:mean(100*rows[p][k]/rows[p]["overlap"] for p in matched)
                                    for k in ("low","edge","unison")})
        for kind in ("low","edge","late"):
            print(kind, sorted(((v[kind],k) for k,v in rows.items()),reverse=True)[:5])
    write(folder/"pairs.tsv",list(detail(before,after)))
    write(folder/"blend122.tsv",list(per_style(before,after)))
    if args.repeat:
        repeat_sparse(folder,before)


if __name__=="__main__":
    main()

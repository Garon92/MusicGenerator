#!/usr/bin/env python3
"""Compare 25/50/75 percent flamenco and piano + pop with two local engine builds."""
import argparse
import csv
import hashlib
import os
from pathlib import Path
from statistics import mean
import subprocess
import tempfile

WEIGHTS = (25, 50, 75)
SEEDS = tuple(974720321 + 7919 * i for i in range(1, 9))

# Reuse the exact player accounting, timing window and self-test from blend122.cpp.
DRIVER = r"""
int main() {
    if (selfTest()) return 1;
    std::cout << "weightA\tgroup\tmetre\tharmonyA\tchordsA\tpadB\tstamp\t"
                 "a\tb\tseed\tbody\tboth\tpianoLead\tunknown"
                 "\tallA\tbarsA\thitsA\tgapA\trolesA\tallB\tbarsB\thitsB\tgapB\trolesB"
                 "\toverlap\tunison\tedge\tlow\tkickBass\tlate\n";
    std::string first, second;
    int weight,seed;
    while (std::cin >> first >> second >> weight >> seed) {
        int a=styleIndex(first), b=styleIndex(second);
        if (a<0 || b<0 || a==b) return 2;
        Settings s; s.styles={{a,weight/100.f},{b,1.f-weight/100.f}};
        Composer composer(seed); composer.set(s);
        auto bar=composer.next();
        auto info=bar.info;
        const Style& p=genres()[b];
        const char* group=first=="piano" ? "piano" : p.club() ? "club" :
                          p.traits[Acoustic]>=.65f ? "acoustic" : "other";
        Pair pair(a,b);
        uint64_t stamp=0xcbf29ce484222325ULL;
        auto put=[&](uint32_t x){stamp=(stamp^x)*1099511628211ULL;};
        for (; bar.info.piece==0; bar=composer.next()) {
            pair.add(bar);
            put(bar.info.section); put(bar.info.metre);
            for (int k:bar.info.patch) put(k);
            for (auto& c:bar.info.harmony->changes) {
                put(c.root); put(c.bass); put(c.mask); put(std::bit_cast<uint32_t>(c.phase));
            }
            for (auto& n:bar.notes) {
                put(n.ch);
                for (float v:{n.beat,n.dur,n.key,n.vel,n.slide,n.slideTime,n.swell,n.pan,
                               n.ms,n.mute,n.legato,n.arc,n.nail,n.scatter})
                    put(std::bit_cast<uint32_t>(v));
            }
        }
        std::cout << weight << '\t' << group << '\t' << info.metre << '\t'
                  << (info.assigned[RHarm]==a) << '\t' << (info.assigned[RComp]==a) << '\t'
                  << (info.assigned[RPad]==b) << '\t' << stamp << '\t';
        pair.emit(seed);
    }
}
"""

def rows(path):
    with path.open(encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter="\t"))

def write(path, records):
    with path.open("w", encoding="utf-8", newline="") as f:
        w=csv.DictWriter(f, fieldnames=records[0], delimiter="\t", lineterminator="\n")
        w.writeheader()
        w.writerows(records)

def require(condition, error):
    if not condition:
        raise ValueError(error)

def run(args, jobs, files):
    def versions():
        return [dict(file=f"{tag}/{file.relative_to(base)}",
                     sha256=hashlib.sha256(file.read_bytes()).hexdigest())
                for tag,base,paths in files for file in paths]
    start=versions()
    source=(args.tools/"blend122.cpp").read_text()
    prefix,sep,_=source.partition("int main(")
    require(sep and "int selfTest()" in prefix, "Unexpected blend122.cpp")
    request="".join(f"{a} {b} {w} {seed}\n" for a,b,w,seed in jobs)
    with tempfile.TemporaryDirectory(dir=args.output) as tmp:
        tmp=Path(tmp).resolve()
        src=tmp/"probe.cpp"
        src.write_text(prefix+DRIVER)
        for tag,base,_ in files[:2]:
            print(tag, len(jobs), flush=True)
            binary=tmp/tag
            subprocess.run([os.environ.get("CXX","c++"), "-std=c++20", "-O3", "-pthread", "-DNDEBUG",
                            "-I", base/"engine/src", src, base/"libengine.a", "-o", binary],
                           env={**os.environ,"TMPDIR":str(tmp)},check=True)
            with (args.output/f"{tag}.tsv").open("w") as f:
                subprocess.run([binary],input=request,text=True,stdout=f,check=True)
    require(start==versions(),"Inputs changed while measuring")
    write(args.output/"versions.tsv",start)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rc3",type=Path)
    parser.add_argument("rc4",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--tools",type=Path,default=Path(__file__).resolve().parent)
    parser.add_argument("--summarize",action="store_true")
    args=parser.parse_args()
    catalog=rows(args.tools/"traits.tsv")
    partners=[r["style"] for r in catalog if r["style"]!="flamenco"]
    floor={r["style"] for r in catalog if r["family"]=="Elektronika" and r["groove"]=="floor"}
    require(len(partners)==len(set(partners))==149,"Expected 149 partners")
    jobs=[(a,b,w,seed) for a,b in [("flamenco",p) for p in partners]+[("piano","pop")]
          for w in WEIGHTS for seed in SEEDS]
    if not args.summarize:
        args.output.mkdir(parents=True,exist_ok=False)
        files=[(v,d,[d/"libengine.a", *sorted((d/"engine/src").glob("*.h"))])
               for v,d in (("rc3",args.rc3),("rc4",args.rc4))]
        files.append(("tools",args.tools,[args.tools/f for f in ("traits.tsv","blend122.cpp")]))
        run(args,jobs,files)
    summarize(args.output,jobs,floor)

def summarize(out,jobs,floor):
    def read(version):
        table=rows(out/f"{version}.tsv")
        require([(r["a"],r["b"],int(r["weightA"]),int(r["seed"])) for r in table]==jobs,
                f"Incomplete or unpaired data in {version}")
        for r in table:
            for k,v in r.items():
                if k not in ("a","b","group"): r[k]=int(v)
            require(0<=r["both"]<=min(r["barsA"],r["barsB"]) and
                    0<max(r["barsA"],r["barsB"])<=r["body"] and
                    r["barsA"]+r["barsB"]-r["both"]<=r["body"] and
                    r["hitsA"]+r["hitsB"]>0 and 0<=r["late"]<=r["kickBass"] and
                    all(0<=r[k]<=r["overlap"] for k in ("edge","unison","low")),
                    "Invalid totals")
        return table
    old,new=read("rc3"),read("rc4")
    require(len(jobs)==3600,"Incomplete combinations")
    require(all(o["group"]==n["group"] for o,n in zip(old,new)),"Changed grouping")
    def counts(group,weight,ids):
        paired=[i for i in ids if old[i]["overlap"] and new[i]["overlap"]]
        record=dict(group=group,weightA=weight,partners=len({old[i]["b"] for i in ids}),
                    n=len(ids),changed=sum(old[i]["stamp"]!=new[i]["stamp"] for i in ids),
                    matched=len(paired))
        for name,db in (("rc3",old),("rc4",new)):
            sample=[db[i] for i in ids]
            side=dict(bothPlayers=sum(bool(r["barsA"] and r["barsB"]) for r in sample),
                      small=sum(10*min(r["hitsA"],r["hitsB"])<r["hitsA"]+r["hitsB"] for r in sample),
                      six=sum(r["metre"]==6 for r in sample),
                      pianoOverPop=sum(bool(r["pianoLead"]) for r in sample),
                      shareA=mean(100*r["hitsA"]/(r["hitsA"]+r["hitsB"]) for r in sample),
                      sharedPct=mean(100*r["both"]/r["body"] for r in sample))
            for k in ("harmonyA","chordsA","body","both","overlap","low","edge","unison",
                      "kickBass","late","unknown","pianoLead"):
                side[k]=sum(r[k] for r in sample)
            for k in ("low","edge","unison"):
                side[k+"Pct"]=mean(100*db[i][k]/db[i]["overlap"] for i in paired) if paired else ""
            for k,v in side.items():
                record[k+"_"+name]=round(v,7) if isinstance(v,float) else v
        for key in ("edge","low","unison"):
            record[key+"Down"]=sum(new[i][key]<old[i][key] for i in ids)
            record[key+"Up"]=sum(new[i][key]>old[i][key] for i in ids)
        return record
    groups,partners,by_seed=[],[],[]
    for weight in WEIGHTS:
        chosen=[i for i,r in enumerate(old) if r["weightA"]==weight]
        fl=[i for i in chosen if old[i]["a"]=="flamenco"]
        groups.append(counts("all_flamenco",weight,fl))
        for group in ("club","acoustic","other","piano"):
            groups.append(counts(group,weight,[i for i in chosen if old[i]["group"]==group]))
        groups.append(counts("electronic_floor",weight,[i for i in fl if old[i]["b"] in floor]))
        for seed in SEEDS:
            by_seed.append(dict(seed=seed,**counts("all_flamenco",weight,[i for i in fl if old[i]["seed"]==seed])))
        six=[i for i in fl if old[i]["metre"]==6]
        if six: groups.append(counts("six",weight,six))
        for a,b in sorted({(old[i]["a"],old[i]["b"]) for i in chosen}):
            ids=[i for i in chosen if old[i]["a"]==a and old[i]["b"]==b]
            partners.append(dict(a=a,b=b,**counts(old[ids[0]]["group"],weight,ids)))
    write(out/"groups.tsv",groups)
    write(out/"seeds.tsv",by_seed)
    write(out/"partners.tsv",partners)
    for r in groups:
        print(r["group"],r["weightA"],r["n"],r["changed"],r["low_rc3"],r["low_rc4"],
              r["edge_rc3"],r["edge_rc4"],r["shareA_rc4"])

if __name__=="__main__":
    main()

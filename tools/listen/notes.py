"""Prints the written notes of a render (--events file): python3 notes.py file.tsv [channel] [from] [to]"""
import sys, collections
N=['C','Db','D','Eb','E','F','Gb','G','Ab','A','Bb','B']
CH=['kick','snare','hats','cym','perc','bass','comp','comp2','pad','arp','lead','counter','stab','tex','riser','impact','timp']
def load(p):
    bars=[]
    for l in open(p):
        f=l.rstrip('\n').split('\t')
        if f[0]=='bar': bars.append({'t':float(f[1]),'piece':int(f[2]),'sec':f[3],'bar':int(f[4]),'bpm':float(f[5]),'beats':float(f[6]),'ch':f[7],'key':int(f[8]),'mode':f[9],'e':float(f[10]),'n':collections.defaultdict(list),'p':{}})
        else: bars[-1]['n'][int(f[1])].append((float(f[2]),float(f[3]),int(f[4]),float(f[5]))); bars[-1]['p'][int(f[1])]=f[6]
    return bars
if __name__=='__main__':
    b=load(sys.argv[1]); c=CH.index(sys.argv[2]) if len(sys.argv)>2 else 10
    a,z=(int(sys.argv[3]),int(sys.argv[4])) if len(sys.argv)>4 else (0,40)
    for i,x in enumerate(b[a:z],a):
        print(f"{i:3d} {x['sec']} {x['ch']:9s} "+' '.join(f"{N[k%12]}{k//12-1}@{t:.2g}/{d:.2g}" for t,d,k,v in sorted(x['n'].get(c,[]))))

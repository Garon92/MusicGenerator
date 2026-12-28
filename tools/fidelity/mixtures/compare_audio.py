"""Optional transport check against the local, already rendered comparison page."""
from pathlib import Path
import argparse
import base64
import hashlib
import json
import sys
import tempfile
import audible122 as audit


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--builder',type=Path,default=Path(__file__).with_name('build.py'))
    parser.add_argument('--panel',type=Path,required=True)
    parser.add_argument('--page',type=Path,required=True)
    parser.add_argument('--build',type=Path,required=True)
    parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--count',type=int,default=6)
    args=parser.parse_args()
    sys.path.insert(0,str(args.panel.resolve()))
    from clips import encode
    from seal import build as signature
    page=args.page.read_text()
    source=page.split('<script type="application/json" id="data">',1)[1].split('</script>',1)[0]
    groups=json.loads(source)['pairs']
    before=signature(args.build)
    checks=[]
    bank=args.build/'app/src/main/assets/bank'
    args.out.mkdir(exist_ok=True,parents=True)
    with tempfile.TemporaryDirectory(dir=args.out) as temp:
        temp=Path(temp).resolve()
        program=audit.one_loader(args.build,temp)
        revised=temp/'transition.py'
        revised.write_text(args.builder.read_text().replace('for seconds in (92, 192, 300):',
                                                            'for seconds in (300,):'))
        mix=audit.builder(revised)
        if not len(mix.PAIRS)==len(groups) or not 1<=args.count<=len(groups):
            raise ValueError('Different pairs')
        for (a,b),group in zip(mix.PAIRS,groups[:args.count]):
            entries=[]
            for left in mix.WEIGHTS:
                styles=a if left==100 else b if not left else f'{a}:{left},{b}:{100-left}'
                pcm,_,_=mix.render(program,bank,styles,group['seed'],temp)
                entries.append((pcm,dict(file=f'{left}.mp3')))
            encode(entries,temp)
            original={c['left']:base64.b64decode(c['audio']) for c in group['clips']}
            for left in mix.WEIGHTS:
                target=hashlib.sha256(original[left]).hexdigest()
                current=audit.sha(temp/f'{left}.mp3')
                checks.append(dict(first=a,second=b,seed=group['seed'],secondPct=100-left,
                                   original=target,one_loader=current,identical=int(target==current)))
            print(a,b,sum(r['identical']for r in checks[-5:]),flush=True)
    if signature(args.build)!=before:
        raise ValueError('Changed engine or bank')
    audit.save(args.out/'transport.tsv',checks)
    if not all(r['identical']for r in checks):
        raise ValueError('Source audio differs')


if __name__=='__main__':
    main()

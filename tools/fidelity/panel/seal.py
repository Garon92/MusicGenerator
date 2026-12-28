"""Record private provenance. Only generated sound and the HTML can be staged."""
import argparse
import csv
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import shutil
import tempfile
from write_page import HERE, check_name, write_page


def sha(path):
    digest=hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1024*1024),b''):
            digest.update(chunk)
    return digest.hexdigest()


def digest_json(value):
    raw=json.dumps(value,sort_keys=True,separators=(',',':'),allow_nan=False)
    return hashlib.sha256(raw.encode()).hexdigest()


def instruments(program,bank):
    # The renderer accepts separate CLI paths. Fingerprint those exact inputs
    # using the same ordered list as the independent build check at import.
    files=sorted(p for p in bank.rglob('*') if p.is_file() and not p.name.startswith('.'))
    if not files:
        raise ValueError(f'No bank in {bank}')
    assets=[(str(p.relative_to(bank)),sha(p)) for p in files]
    return [sha(program),hashlib.sha256(json.dumps(assets).encode()).hexdigest()]


def build(path):
    return instruments(path/'mgen',path/'app/src/main/assets/bank')


def render_tools():
    return dict(renderer=sha(HERE/'clips.py'),sealer=sha(HERE/'seal.py'),traits=sha(HERE.parent/'traits.tsv'))


def fingerprints():
    return dict(pools=sha(HERE/'groups.txt'),questionnaire=sha(HERE/'template.html'),
                options=sha(HERE/'write_page.py'),**render_tools())


def render_record(meta,items,number):
    # This private sidecar is written only after stable inputs and MP3s.
    # It binds the clip-to-build mapping, not just the set of audio files.
    return dict(version=1,round=number,manifest=digest_json(items),
                inputs={k:meta[k] for k in ('base','candidate','traits','renderer','sealer')})


def valid_digest(value):
    return isinstance(value,str) and re.fullmatch('[0-9a-f]{64}',value) is not None


def round_seed(style,number):
    # Shared by clips.py and the importer without loading audio dependencies.
    prefix=hashlib.sha256(f'panel-122-{number}-{style}'.encode()).digest()[:4]
    return 1+int.from_bytes(prefix,'big')%2000000000


def check_round(items,number):
    if type(number) is not int or number<0:
        raise ValueError('Invalid study round')
    with (HERE.parent/'traits.tsv').open(encoding='utf-8-sig') as f:
        labels={r['style'] for r in csv.DictReader(f,delimiter='\t')}
    groups=Counter((r['style'],r['group']) for r in items)
    if (len(labels)!=150 or any(groups[k,g]!=1 for k in labels for g in ('candidate','base'))
            or any(k not in labels or g not in ('candidate','base','reference') or n!=1
                   for (k,g),n in groups.items())):
        raise ValueError('Incomplete study or duplicate group')
    for r in items:
        if r['group']!='reference':
            if type(r.get('seed')) is not int or r['seed']!=round_seed(r['style'],number):
                raise ValueError('Render seed does not match study round')
    return labels


def check_sources(items):
    """A WAV must retain one artist code even across different listening rounds."""
    artists={}
    for r in items:
        if r['group']=='reference':
            source,artist=r.get('source'),r.get('artist')
            if not valid_digest(source) or not valid_digest(artist):
                raise ValueError('Missing reference source or artist digest')
            if artists.setdefault(source,artist)!=artist:
                raise ValueError('Conflicting artists for the same reference source')


def reference_info(root,style,number,files=None):
    """Fingerprint the selected bytes, artist and the full ordered WAV list."""
    if files is None:
        files=sorted((root/style).glob('*.wav'))
    if type(number) is not int or not 0<=number<len(files):
        raise ValueError('Missing reference for the requested round')
    wav=files[number]
    code=wav.with_suffix('.artist').read_text(encoding='utf-8').strip()
    if not code:
        raise ValueError('Missing reference artist code')
    return dict(source=sha(wav),artist=hashlib.sha256(code.encode()).hexdigest(),
                wav_order=digest_json([p.name for p in files]))


def references_for(root,styles,number):
    # Keep the actual selected paths in memory only. Do not select again
    # inside individual render workers or expose names in a study export.
    plan={}
    if root is not None:
        if not root.is_dir():
            raise ValueError('Missing reference directory')
        for style in styles:
            files=sorted((root/style).glob('*.wav'))
            if number<len(files):
                plan[style]=(files[number],reference_info(root,style,number,files))
    return plan


def check_media(directory,items,required=False):
    """A detached registry keeps digests. A local zvuk/ must match in full."""
    folder=directory/'zvuk'
    if folder.is_symlink():
        raise ValueError('Expected a local recording folder')
    present=required or folder.exists()
    ids=set()
    digests=set()
    for r in items:
        check_name(r)
        if not valid_digest(r.get('sha256')) or type(r.get('bytes')) is not int or r['bytes']<=0:
            raise ValueError('Missing or invalid recording digest or size')
        if r['id'] in ids or r['sha256'] in digests:
            raise ValueError('Duplicate recording')
        ids.add(r['id'])
        digests.add(r['sha256'])
        if present:
            path=directory/r['file']
            if (path.is_symlink() or not path.is_file() or path.stat().st_size!=r['bytes']
                    or sha(path)!=r['sha256']):
                raise ValueError('Recording differs from render')


def check_render(directory,meta,items,number,record,required=False):
    if any(r['group']=='reference' and not valid_digest(r.get('wav_order')) for r in items):
        raise ValueError('Missing ordered WAV fingerprint')
    if not isinstance(record,dict) or digest_json(record)!=digest_json(render_record(meta,items,number)):
        raise ValueError('Build, round or clip manifest differs from render')
    # Imported private.json files can travel alone. If adjacent render
    # evidence is present it must agree with the sealed copy.
    for name,value in [('clips.json',items),('render.json',record)]:
        path=directory/name
        if required or path.exists() or path.is_symlink():
            if (path.is_symlink() or not path.is_file()
                    or digest_json(json.loads(path.read_text(encoding='utf-8')))!=digest_json(value)):
                raise ValueError('Different local render record: '+name)
    check_media(directory,items,required)


def check_registry(directory,study):
    page=directory/'index.html'
    if not valid_digest(study.get('html')):
        raise ValueError('Missing or invalid questionnaire digest')
    if page.is_symlink() or (page.exists() and (not page.is_file() or sha(page)!=study['html'])):
        raise ValueError('Questionnaire differs from registry')
    check_render(directory,study['builds'],study['clips'],study['round'],study.get('render'))


def registry(directory,base,candidate,stage=None,references=None,number=0):
    clips=directory/'clips.json'
    items=json.loads(clips.read_text())
    if stage and any(r['group']=='reference' for r in items):
        raise ValueError('Never publish reference material')
    labels=check_round(items,number)
    if stage and (stage.exists() or directory.resolve() == stage.resolve()):
        raise FileExistsError(stage)
    record_path=directory/'render.json'
    if not record_path.is_file():
        raise ValueError('Missing render evidence. Generate a new study.')
    record=json.loads(record_path.read_text(encoding='utf-8'))
    def verify():
        meta=dict(base=build(base),candidate=build(candidate),**fingerprints())
        if meta['base']==meta['candidate']:
            raise ValueError('Matched builds')
        check_render(directory,meta,items,number,record,required=True)
        planned=references_for(references,labels,number)
        actual={r['style']:{k:r.get(k) for k in ('source','artist','wav_order')}
                for r in items if r['group']=='reference'}
        if actual!={k:info for k,(_,info) in planned.items()}:
            raise ValueError('Reference selection, artist or WAV order differs from render')
        return meta
    meta=verify()
    for r in items:
        if not (0<r['peak']<.985 and -70<r['lufs']<0):
            raise ValueError('Unusable recording')
    check_sources(items)
    for k in labels:
        levels=[r['lufs'] for r in items if k==r['style']]
        if max(levels)-min(levels)>.2:
            raise ValueError('Uneven pair: '+k)
    page=directory/'index.html'
    write_page(clips,page)
    html=sha(page)
    if verify()!=meta or page.is_symlink() or sha(page)!=html:
        raise ValueError('Study changed during sealing')
    private=dict(builds=meta,html=html,clips=items,round=number,render=record)
    (directory/'private.json').write_text(json.dumps(private,indent=2,allow_nan=False)+'\n')
    if stage:
        # Never copy a directory containing the answer key. Move atomically.
        stage.parent.mkdir(parents=True,exist_ok=True)
        with tempfile.TemporaryDirectory(dir=stage.parent) as temp:
            out=Path(temp)/'public'
            (out/'zvuk').mkdir(parents=True)
            shutil.copyfile(page,out/'index.html')
            if sha(out/'index.html')!=html:
                raise ValueError('Bad page copy')
            for r in items:
                shutil.copyfile(directory/r['file'],out/r['file'])
                if sha(out/r['file'])!=r['sha256']:
                    raise ValueError('Bad copy')
            out.rename(stage)
    return private


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--dir',type=Path,required=True)
    p.add_argument('--base',type=Path,required=True)
    p.add_argument('--candidate',type=Path,required=True)
    p.add_argument('--stage',type=Path,help='Optional NEW folder for generated pilot only')
    p.add_argument('--references',type=Path,help='Same local, private folder as clips.py')
    p.add_argument('--round',type=int,default=0)
    a=p.parse_args()
    print(len(registry(a.dir,a.base,a.candidate,a.stage,a.references,a.round)['clips']),'clips')

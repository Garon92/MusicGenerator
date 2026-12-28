"""Write a self-contained offline questionnaire next to the zvuk/ directory."""
import argparse
import base64
import csv
from hashlib import sha256
from html import escape
import json
from pathlib import Path
import re

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
ID = re.compile(r'[0-9a-f]{24}')


def check_name(clip):
    key = clip.get('id')
    if not isinstance(key, str) or not ID.fullmatch(key) or clip.get('file') != f'zvuk/{key}.mp3':
        raise ValueError('Expected an opaque ID and matching local MP3 in zvuk/')


def questions(clips, styles):
    """Hide versions and seeds. Draw once per family of alternatives for each listener."""
    labels = {s['style']: s for s in styles}
    if len(labels) != len(styles) or len({s['name'] for s in styles}) != len(styles):
        raise ValueError('Ambiguous genre names')
    if not clips:
        raise ValueError('No recordings')
    ids, files, sounds = set(), set(), {}
    for c in clips:
        check_name(c)
        k, key, file = c['style'], c['id'], c['file']
        if c['group'] not in ('base', 'candidate', 'reference') or k not in labels:
            raise ValueError('Unknown version or genre')
        if key in ids or file in files:
            raise ValueError('Duplicate recording')
        ids.add(key)
        files.add(file)
        sounds.setdefault(k, []).append([key, file])

    # The listener hears one target from each disjoint pool. A target
    # and three alternatives are sampled together, uniformly without
    # replacement, then shuffled again before display.
    pools = [line.split() for line in (HERE/'groups.txt').read_text().splitlines() if line.strip()]
    if (any(len(pool)<4 for pool in pools) or
            sorted(k for pool in pools for k in pool)!=sorted(labels)):
        raise ValueError('The pools must partition the genre catalogue')
    items = []
    for pool in pools:
        if not any(k in sounds for k in pool):
            continue
        if not all(k in sounds for k in pool):
            raise ValueError('Incomplete pool of alternatives')
        for k in pool:
            if labels[k]['neighbor'] not in labels or labels[k]['neighbor']==k:
                raise ValueError(f'No valid neighbour for {k}')
            items.append(dict(sounds=sorted(sounds[k]), style=k,
                              neighbor=labels[k]['neighbor'], pool=pool))
    return dict(names={k: v['name'] for k, v in labels.items()}, items=items)


def payload(clips, styles=None):
    if styles is None:
        with (HERE.parent/'traits.tsv').open(encoding='utf-8-sig', newline='') as f:
            styles = list(csv.DictReader(f, delimiter='\t'))
    data = questions(clips, styles)
    raw = json.dumps(data, ensure_ascii=False, separators=(',', ':')).replace('<', '\\u003c')
    return data, raw, sha256(raw.encode()).hexdigest()[:20]


def study_key(clips, styles=None):
    return payload(clips, styles)[2]


def write_page(clips, out):
    data, raw, key = payload(json.loads(clips.read_text(encoding='utf-8')))
    for entry in data['items']:
        for _, name in entry['sounds']:
            source = out.parent/name
            if not source.is_file() or source.stat().st_size == 0:
                raise FileNotFoundError(source)
    page = (HERE/'template.html').read_text(encoding='utf-8')
    for family in ('Manrope', 'Unbounded'):
        font = ROOT/'docs/pismo'/(family.lower()+'.woff2')
        encoded = base64.b64encode(font.read_bytes()).decode('ascii')
        licence = (ROOT/'licences'/(family+'-OFL.txt')).read_text(encoding='utf-8')
        page = page.replace('__'+family+'__', encoded).replace('__'+family+'OFL__', escape('\n'.join(line.rstrip() for line in licence.split('\n'))))
    page = page.replace('__KEY__', key).replace('__DATA__', raw)
    out.write_text(page, encoding='utf-8')
    print(f"{len(data['items'])} styles. Wrote {out}")


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--clips', required=True, type=Path)
    parser.add_argument('--out', required=True, type=Path)
    args = parser.parse_args()
    write_page(args.clips, args.out)

"""Populate a local cache of numerical descriptors. Never requests audio.

MediaEval label TSVs are local inputs. A second, pre-existing
AcousticBrainz cache can be used read-only. Network only with --fetch.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import time
from urllib.request import Request, urlopen
import unicodedata

from audio import reference_features

LABELS = Path(__file__).with_name('references-labels.tsv')
MBID = re.compile('[0-9a-f]{8}(-[0-9a-f]{4}){3}-[0-9a-f]{12}')


def table(filename):
    with open(filename, encoding='utf-8-sig', newline='') as f:
        yield from csv.DictReader(f, delimiter='\t')


def save(filename, fields, records):
    with open(filename, 'w', encoding='utf-8', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=fields, delimiter='\t', lineterminator='\n')
        writer.writeheader()
        writer.writerows(records)


def candidates(root, dest):
    # Sparse tagged styles first at allocation time. Prefer albums with one
    # subgenre, and one recording per album, chosen independently of audio.
    labels = {row['style']: row['recording_tag'].split(';') for row in table(LABELS) if row['recording_tag']}
    lookup = {}
    for key, items in labels.items():
        for rank, entry in enumerate(items):
            parts = entry.split('+')
            lookup.setdefault(parts[-1], []).append((key, rank, parts))
    best = {key: {} for key in labels}
    files = [root/'discogs.tsv', root/'lastfm.tsv', dest/'tagtraum.tsv']
    files += [dest/(name+'-validation.tsv') for name in ('discogs', 'lastfm', 'tagtraum')]
    for path in files:
        with path.open(encoding='utf-8') as f:
            next(f)
            for line in f:
                rid, album, *tags = line.rstrip().split('\t')
                if not album:
                    continue
                for tag in tags:
                    for key, rank, parts in lookup.get(tag, ()):
                        if not all(t in tags for t in parts):
                            continue
                        # A single recording may have several labels or annotation sources.
                        order = ((rank, 'validation' in path.stem, len(tags)), hashlib.sha256(rid.encode('ascii')).hexdigest(), rid, path.stem)
                        if album not in best[key] or order < best[key][album]:
                            best[key][album] = order
    rows = {style: [[val[2], album, val[3]] for album, val in sorted(top.items(), key=lambda x: x[1])[:128*len(labels[style])]]
            for style, top in best.items()}
    if not all(rows.values()):
        raise ValueError([key for key, v in rows.items() if not v])
    (dest/'candidates.json').write_text(json.dumps(rows, indent=1))
    return rows


def fetch(ids, cache):
    for p in range(0, len(ids), 24):
        batch = ids[p:p+24]
        url = 'https://acousticbrainz.org/api/v1/low-level?recording_ids=' + ';'.join(batch)
        for attempt in range(5):
            try:
                request = Request(url, headers={'User-Agent': 'MusicGeneratorFidelity/1.21 https://github.com/Garon92/MusicGenerator'})
                with urlopen(request, timeout=30) as f:
                    data = json.load(f)
                    if int(f.headers.get('x-ratelimit-remaining', '99')) < 3:
                        time.sleep(int(f.headers.get('x-ratelimit-reset-in', '11')) + 1)
                break
            except (OSError, ValueError):
                if attempt == 4:
                    raise
                time.sleep(2**(attempt + 1))
        for rid in batch:
            record = data.get(rid, {}).get("0", {})
            if record and 'spectral_centroid' not in record.get('lowlevel', {}):
                raise ValueError(f'Incomplete feature projection for {rid}')
            if record:
                record = parse(record)
            target = cache/rid
            temp = target.with_suffix('.tmp')
            temp.write_text(json.dumps(record))
            temp.replace(target)
        print(f'{min(p+24,len(ids))}/{len(ids)} recordings queried', flush=True)
        time.sleep(0.35)


def canonical(name):
    name = re.split(r' feat[. ]| ft[. ]| meets | presents | vs[. ]| & | with ', name.lower())[0]
    return ''.join(ch for ch in unicodedata.normalize("NFKD", name.removeprefix('the ')) if ch.isalnum())


def parse(obj):
    if not obj:
        return
    tags = obj['metadata'].get('tags', {})
    artist = (tags.get('artist') or [''])[0].strip()
    title = (tags.get('title') or [''])[0].strip()
    artists = [aid.lower() for aid in tags.get('musicbrainz_artistid', []) if MBID.fullmatch(aid.lower())]
    duration = obj['metadata']['audio_properties']['length']
    if (not artists or not title or not 85 <= duration <= 600 or
        canonical(artist) in ('', 'va', 'various', 'variousartists', 'unknownartist', 'unknown', 'anonymous', 'soundtrack')):
        return
    try:
        values = reference_features(obj)
    except (ValueError, KeyError, TypeError, ZeroDivisionError):
        return
    if values['tempo'] <= 0 or values['onsets'] <= 0:
        return
    return dict(artist=artist, recording=title, artist_mbid=';'.join(artists), seconds=round(duration, 3), **values)


def select(groups, archived, cache, history, target):
    # Reserve distinct names, credited artist IDs, albums and recordings
    # globally, including across near neighbours and between both splits.
    used = set()
    rows = []
    missing = []
    for key in sorted(groups, key=lambda a: (len(groups[a]), a)):
        keep = []
        needs = 0
        for rid, album, source in groups[key]:
            if len(keep) >= target:
                break
            if len(keep) + needs >= target + 4:
                break
            if not MBID.fullmatch(rid) or not MBID.fullmatch(album):
                raise ValueError('Malformed recording or album ID')
            if used.intersection((rid, album)):
                continue
            path = archived/rid if (archived/rid).exists() else cache/rid
            if not path.exists():
                missing.append(rid)
                needs += 1
                continue
            obj = json.loads(path.read_text())
            row = parse(obj) if path.parent == archived else obj
            if not row:
                continue
            identifiers = {rid, album, canonical(row['artist']), *row['artist_mbid'].split(';')}
            if identifiers.intersection(used | history):
                continue
            keep.append(dict(style=key, split='', recording_mbid=rid, release_mbid=album, source=source, **row))
            used.update(identifiers)
        # Interleave holdout and development albums in label-specificity order.
        for i, row in enumerate(keep):
            row['split'] = 'test' if i % 5 in (2, 4) else 'train'
        print(key, len(keep), needs)
        rows.extend(keep)
    return rows, list(dict.fromkeys(missing))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, default=Path('.local/fidelity'))
    parser.add_argument('--out', type=Path, default=Path('.local/121/ref'))
    parser.add_argument('--fetch', action='store_true')
    parser.add_argument('--target', type=int, default=20)
    args = parser.parse_args()
    cache = args.out/'data'
    cache.mkdir(parents=True, exist_ok=True)
    groups = candidates(args.data, args.out)
    if args.target < 10:
        parser.error('At least ten artists are required for an evaluation')
    history = set()
    if (args.data/'probe.tsv').exists():
        for r in table(args.data/'probe.tsv'):
            history.update((r['recording_mbid'], r['artist_mbid'], canonical(r['artist'])))
    while True:
        rows, pending = select(groups, args.data/'data', cache, history, args.target)
        print(f'{len(rows)} selected, {len(pending)} without cache', flush=True)
        if not pending:
            save(args.out/'acoustic.tsv', list(rows[0]), rows)
            break
        if not args.fetch:
            parser.error('Missing numerical descriptors. Pass --fetch to query AcousticBrainz.')
        fetch(pending, cache)


if __name__ == '__main__':
    main()

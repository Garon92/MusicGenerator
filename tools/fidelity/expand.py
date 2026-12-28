"""Build the 1.22 reference panel. Only precomputed metadata, no audio.

All 1.21 identities are retired from testing, including old development IDs.
Old results remain read-only inputs. Run --fetch only when preparing the panel.
"""
import argparse
from ast import literal_eval
from collections import Counter, defaultdict
import csv
from hashlib import sha256
import json
from pathlib import Path
import re
import numpy as np

from expand_tags import matching
from references_artists import FIELDS, pulse_representative, zipped
from references_fetch import LABELS, canonical, fetch, parse, save, table

RETIRED = {'', 'va', 'anonymous', 'unknownartist', 'unknown', 'various', 'variousartists', 'soundtrack'}


def leader(name):
    # Distinct project IDs are sometimes credited to the same bandleader.
    first = re.split(r' and (?:his|her|their) | and the army airforce ', name.lower())[0]
    if '/' in first and ' ' in first.split('/')[0]:
        first = first.split('/')[0]
    return canonical(first)


def identities(row):
    if 'recording_mbid' in row:
        keys = set(re.split('[;/]', row['artist_mbid']))
        keys.update([row['recording_mbid'], row.get('release_mbid', '')])
    else:
        keys = {row['id'], row['pulse_track']}
    return (keys - {''}) | {canonical(row['artist']), leader(row['artist'])}


def hashes(row):
    return sha256(row['id'].encode()).hexdigest()


def additional_profiles(tracks, tags):
    groups, labels, names = defaultdict(list), defaultdict(set), {}
    seen = set()
    for aid, name, genres, key, row in tracks:
        if not aid or not key or key in seen or not genres:
            continue
        hits = tags.intersection(genres)
        if not hits or not row['tempo'] or not all(row.get(k) for k in FIELDS):
            continue
        duration = row['duration_ms']
        if duration and not 85000 <= float(duration) <= 600000:
            continue
        vector = np.array([float(row[k]) for k in FIELDS])
        if not np.all(np.isfinite(vector)) or float(row['tempo']) <= 0:
            continue
        seen.add(key)
        groups[aid].append((key, vector))
        labels[aid].update(hits)
        names.setdefault(aid, name)
    for aid, records in groups.items():
        matrix = np.array([v for _, v in records])
        tempo = FIELDS.index('tempo')
        index = pulse_representative(matrix[:, tempo])
        profile = np.median(matrix, axis=0)
        profile[tempo] = matrix[index, tempo]
        yield dict(id=aid, artist=names[aid], labels='|'.join(sorted(labels[aid])),
                   tracks=len(records), pulse_track=records[index][0], **dict(zip(FIELDS, profile)))


def mgd_tracks(archive):
    artists = {r['artist_id']: (r['name'], literal_eval(r['genres'] or '[]')) for r in
               zipped(archive, 'artists/spotify_artists_info_complete.csv', '\t')}
    for r in zipped(archive, 'songs/spotify_hit_songs_dataset_complete.csv', '\t'):
        aid = literal_eval(r['artist_id'])[0]
        if aid in artists:
            yield aid, *artists[aid], r['song_id'], r


def fostenko_tracks(path):
    # No artist IDs are provided. Do not invent Spotify identifiers.
    with path.open(encoding='utf-8-sig', newline='') as f:
        for r in csv.DictReader(f):
            name = r['track_artists'].strip()
            if name and r['genres'] and r['genres'] != '[]':
                yield 'name:' + canonical(name), name, literal_eval(r['genres']), r['track_id'], r


# These are explicit regional drill labels. Drill and bass is unrelated.
REGIONAL_DRILL = {'uk drill', 'brooklyn drill', 'new york drill', 'chicago drill', 'philly drill'}


def sparse_tracks(path):
    with path.open(encoding='utf-8-sig', newline='') as f:
        for r in csv.DictReader(f):
            if any(k in r['genres'] for k in ('polka', 'drill', 'highlife')):
                yield r


def supplementary(path, credits):
    for r in table(path):
        key = r['track_id']
        artist = credits.get(key)
        name = r['track_artists'].strip()
        tags = set(literal_eval(r['genres']))
        if artist:
            yield artist[0], artist[1], tags & {'polka', 'drill', 'highlife'}, key, r
        elif name and not tags.intersection({'drill'}):
            yield 'name:' + canonical(name), name, tags & REGIONAL_DRILL, key, r


def descriptor(row, data, old, out):
    rid, album, source = row
    if not all(re.fullmatch('[a-f0-9-]{36}', x) for x in [rid, album]):
        raise ValueError('Malformed recording identifier')
    for folder in (data, old, out):
        path = folder / 'data' / rid
        if path.is_file():
            obj = json.loads(path.read_text())
            record = parse(obj) if folder == data else obj
            if record:
                return dict(recording_mbid=rid, release_mbid=album, source=source, **record)
            return None
    raise FileNotFoundError(rid)


def select(previous, candidates, used, limit=50, dev=30):
    """Previous 1.21 rows are development only. First serve the scarcest label.

    The test set gets up to 20 unseen artists. Any excess can top up
    development. Neither timbre nor scores enter any selection decision.
    """
    retained = defaultdict(list)
    for row in previous:
        retained[row['style']].append(row)
    for key in sorted(set(retained) | set(candidates), key=lambda k: (len(candidates.get(k, [])), k)):
        current = retained[key][:dev]
        fresh = []
        for row in candidates.get(key, []):
            keys = identities(row)
            if not used.isdisjoint(keys):
                continue
            used.update(keys)
            fresh.append(row)
            if len(fresh) + len(current) == limit:
                break
        current = retained[key][:max(dev, limit-len(fresh))]
        reserve = min(limit-dev, len(fresh), (len(fresh)+len(current))*2//5)
        for row in current + fresh[reserve:]:
            yield {**row, 'style': key, 'split': 'train'}
        for row in fresh[:reserve]:
            yield {**row, 'style': key, 'split': 'test'}


def counts(mapping, acoustic, artists):
    a, b = [Counter((r['style'], r['split']) for r in rows) for rows in (acoustic, artists)]
    for k, item in mapping.items():
        count = dict(acoustic_train=a[k, 'train'], acoustic_test=a[k, 'test'],
                     artist_train=b[k, 'train'], artist_test=b[k, 'test'])
        direct = sum(n for name, n in count.items() if item['proxy'] not in
                     ('both', 'recording' if name.startswith('acoustic') else 'artist'))
        yield dict(style=k, **count, total=sum(count.values()), direct=direct)


def audit(rows, retired):
    seen = set()
    for r in rows:
        keys = identities(r)
        if seen.intersection(keys) or (r['split'] == 'test' and retired.intersection(keys)):
            raise ValueError(f'Artist, track or release collision for {r["style"]}')
        seen.update(keys)


def build(args):
    old, data, out = args.previous, args.data, args.out
    if out.resolve() == old.resolve():
        raise ValueError('Choose a fresh output directory')
    (out/'data').mkdir(exist_ok=True, parents=True)
    mapping = {r['style']: r for r in table(LABELS)}
    acoustic = list(table(old/'acoustic.tsv'))
    artists = list(table(old/'artists.tsv'))
    retired = RETIRED.copy()
    for row in [*acoustic, *artists, *table(data/'probe.tsv')]:
        retired.update(identities(row))
    prior = RETIRED.copy()
    def unique(rows):
        for row in rows:
            keys = identities(row)
            if prior.isdisjoint(keys):
                prior.update(keys)
                yield row
    acoustic = list(unique(acoustic))
    artists = list(unique(artists))
    used = retired.copy()
    groups = json.loads((old/'candidates.json').read_text())
    def shortlist(groups):
        pool = defaultdict(list)
        missing = []
        for key, group in sorted(groups.items()):
            for track in group:
                if not used.isdisjoint(track[:2]):
                    continue
                try:
                    row = descriptor(track, data, old, out)
                except FileNotFoundError:
                    missing.append(track[0])
                    continue
                if row and used.isdisjoint(identities(row)):
                    pool[key].append(row)
        if missing:
            if args.fetch:
                fetch(list(dict.fromkeys(missing)), out/'data')
                return shortlist(groups)
            raise ValueError(f'{len(missing)} uncached descriptor requests. Use --fetch to populate.')
        return pool

    initial = shortlist({k: rows[:75] for k, rows in groups.items()})
    current = Counter(r['style'] for r in select(acoustic, initial, used.copy()) if r['split'] == 'test')
    requests = {k: (rows if current[k] < 10 else rows[:75]) for k, rows in groups.items()}
    for k in args.tags:
        records = json.loads((out/'tags'/(k+'.json')).read_text())['recordings']
        requests.setdefault(k, []).extend(matching(records, mapping[k]['artist_tag']))
    pool = shortlist(requests)
    # New labels need minimum support for both training and comparison.
    provisional = list(select(acoustic, pool, used.copy()))
    totals = Counter(r['style'] for r in provisional)
    pool = {k: rows for k, rows in pool.items() if totals[k] >= 10}
    selected = list(select(acoustic, pool, used))
    lookup = {r['artist_tag']: r['style'] for r in mapping.values()}
    base_tags = set(lookup)
    additional = [('mgd', mgd_tracks(data/'rank/charts/MGDplus.zip'))]
    if args.fostenko:
        additional.append(('fostenko', fostenko_tracks(args.fostenko)))
    if args.credits:
        if not args.fostenko:
            raise ValueError('Credit resolution requires the corresponding archive')
        subset = out/'sparse.tsv'
        if not subset.exists():
            rows = list(sparse_tracks(args.fostenko))
            save(subset, list(rows[0]), rows)
        credits = json.loads(args.credits.read_text())
        additional.append(('credits', supplementary(subset, credits)))
        lookup.update({key: 'drill' for key in REGIONAL_DRILL})
    sources = [('legacy', old/'artist_pool.tsv')]
    for name, iterator in additional:
        path = out/(name+'_pool.tsv')
        if not path.exists() or name == 'credits':
            temp = path.with_suffix('.tmp')
            save(temp, ['id', 'artist', 'labels', 'tracks', 'pulse_track', *FIELDS],
                 additional_profiles(iterator, set(lookup) if name == 'credits' else base_tags))
            temp.replace(path)
        sources.append((name, path))
    pool = defaultdict(list)
    origin = {}
    for name, path in sources:
        for row in sorted(table(path), key=hashes):
            if used.isdisjoint(identities(row)):
                origin.setdefault((row['id'],row['pulse_track']), name)
                for tag in row['labels'].split('|'):
                    pool[lookup[tag]].append(row)
    pool['drill'].sort(key=lambda row: 'drill' not in row['labels'].split('|'))
    secondary = list(select(artists, pool, used))
    audit(selected + secondary, retired)
    output = list(counts(mapping, selected, secondary))
    for filename, rows in [('acoustic', selected), ('artists', secondary), ('counts', output)]:
        save(out/(filename+'.tsv'), rows[0], rows)
    print('Artist origins:',Counter(origin.get((r['id'], r['pulse_track']), '1.21') for r in secondary))
    print('Acoustic', len(selected), 'artist', len(secondary),
          'fresh', sum(r['split'] == 'test' for r in selected + secondary))
    for col in ('acoustic_test','artist_test','total','direct'):
        print(col,{n: sum(r[col]>=n for r in output) for n in (1,4,10,20,30,40,50)})
    print('Shortage:',[(r['style'],r['total']) for r in output if r['total']<30])
    print('No fresh test:', [r['style'] for r in output if not r['acoustic_test']+r['artist_test']])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, default=Path('.local/fidelity'))
    parser.add_argument('--previous', type=Path, default=Path('.local/121/ref'))
    parser.add_argument('--out', type=Path, default=Path('.local/122/ref'))
    parser.add_argument('--tags', nargs='*', default=[])
    parser.add_argument('--fetch', action='store_true')
    parser.add_argument('--credits', type=Path)
    parser.add_argument('--fostenko', type=Path)
    build(parser.parse_args())

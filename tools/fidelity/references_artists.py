"""Secondary artist profiles from metadata only, kept apart from Essentia scores."""
from ast import literal_eval
import argparse
from collections import defaultdict
import csv
import hashlib
from io import TextIOWrapper
from pathlib import Path
from zipfile import ZipFile
import numpy as np

from references_fetch import LABELS, canonical, save, table

FIELDS = 'danceability energy acousticness valence speechiness tempo time_signature instrumentalness'.split()


def zipped(path, member, delimiter=','):
    with ZipFile(path) as archive, archive.open(member) as f:
        yield from csv.DictReader(TextIOWrapper(f, encoding='utf-8-sig', newline=''), delimiter=delimiter)


def pulse_representative(tempo):
    # Circular median over observed pulses. An ordinary BPM median of 87
    # and 174 would be 130.5, a pulse neither observation contains.
    if len(tempo) == 1:
        return 0
    phase = np.log2(tempo) % 1
    x = np.sort(phase)
    grid = np.r_[x-1, x, x+1]
    prefix = np.r_[0., np.cumsum(grid)]
    mid = np.searchsorted(grid, phase)
    left = np.searchsorted(grid, phase-.5)
    right = left + len(x)
    cost = ((mid-left)*phase - (prefix[mid]-prefix[left]) +
            (prefix[right]-prefix[mid]) - (right-mid)*phase)
    return int(np.flatnonzero(cost < cost.min()+1e-8)[0])


def artists(root):
    # The newer MGD+ taxonomy complements artist labels from the 600k archive.
    tags = {r['artist_tag'] for r in table(LABELS)}
    names, labels = {}, defaultdict(set)
    tracks = root/'spotify-dataset-19212020-600k-tracks.zip'
    for row in zipped(tracks, 'artists.csv'):
        if row['genres'] == '[]':
            continue
        hits = tags.intersection(literal_eval(row['genres']))
        if hits:
            names[row['id']] = row['name']
            labels[row['id']].update(hits)
    for row in zipped(root/'charts/MGDplus.zip', 'artists/spotify_artists_info_complete.csv', '\t'):
        hits = tags.intersection(literal_eval(row['genres'] or '[]'))
        if hits:
            names.setdefault(row['artist_id'], row['name'])
            labels[row['artist_id']].update(hits)
    seen, groups = set(), defaultdict(list)
    for path, member, key in [(tracks, 'tracks.csv', 'id_artists'),
                              (root/'spotify-12m-songs.zip', 'tracks_features.csv', 'artist_ids')]:
        for row in zipped(path, member):
            if row['id'] in seen:
                continue
            seen.add(row['id'])
            aid = row[key][2:24]  # First Spotify ID in the serialized list.
            if aid in names and 85000 <= int(row['duration_ms']) <= 600000 and float(row['tempo']) > 0:
                vector = [float(row[k]) for k in FIELDS]
                if all(np.isfinite(vector)):
                    groups[aid].append((row['id'], vector))
    for aid, records in groups.items():
        vectors = np.array([v for _, v in records])
        tempo = FIELDS.index('tempo')
        mid = pulse_representative(vectors[:, tempo])
        profile = np.median(vectors, axis=0)
        profile[tempo] = vectors[mid, tempo]
        yield dict(id=aid, artist=names[aid], labels='|'.join(sorted(labels[aid])), tracks=len(vectors),
                   pulse_track=records[mid][0], **dict(zip(FIELDS, profile)))


def sample(records, acoustic, excluded, target):
    # Work in order of scarcity. One vote per artist across the entire sample;
    # every label retains its own set of performers, even with multi-label acts.
    lookup = {row['artist_tag']: row['style'] for row in table(LABELS)}
    pools = {style: [] for style in lookup.values()}
    for row in records:
        for tag in row['labels'].split('|'):
            pools[lookup[tag]].append(row)
    used = {canonical(a['artist']) for a in acoustic} | excluded | {'variousartists', 'anonymous', 'unknownartist', ''}
    for style in sorted(pools, key=lambda x: (len(pools[x]), x)):
        pool = sorted(pools[style], key=lambda row: hashlib.sha256(row['id'].encode()).hexdigest())
        index = 0
        for row in pool:
            code = canonical(row['artist'])
            if code in used:
                continue
            used.add(code)
            yield dict(style=style, split='test' if index % 5 in (2, 4) else 'train', **row)
            index += 1
            if index >= target:
                break
        if index < 10:
            print(f'Only {index} artist-level references for {style}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, default=Path('.local/fidelity'))
    parser.add_argument('--out', type=Path, default=Path('.local/121/ref'))
    parser.add_argument('--target', type=int, default=40)
    args = parser.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    records = args.out/'artist_pool.tsv'
    if not records.exists():
        save(records, ['id', 'artist', 'labels', 'tracks', 'pulse_track', *FIELDS], artists(args.data/'rank'))
    pilot = args.data/'probe.tsv'
    excluded = {canonical(r['artist']) for r in table(pilot)} if pilot.exists() else set()
    rows = list(sample(table(records), table(args.out/'acoustic.tsv'), excluded, args.target))
    save(args.out/'artists.tsv', rows[0], rows)
    print(f'{len(rows)} distinct primary artists, {len(set(r["style"] for r in rows))} labels')


if __name__ == '__main__':
    main()

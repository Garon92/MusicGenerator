"""Resolve a few missing credits for sparse labels from public HTML metadata.

No media requests. The local cache contains only the matching music:musician
fields. A missing, conflicting, or multiple credit is never imputed.
"""
import argparse
from ast import literal_eval
import csv
from html.parser import HTMLParser
import json
from pathlib import Path
import re
import time
from urllib.error import HTTPError
from urllib.request import Request, urlopen

ID = re.compile('[a-zA-Z0-9]{22}')
BASE = 'https://open.spotify.com/'


class Credit(HTMLParser):
    def __init__(self):
        super().__init__()
        self.values = {}

    def handle_starttag(self, tag, attrs):
        if tag != 'meta':
            return
        tags = dict(attrs)
        key = tags.get('name', tags.get('property'))
        if key in ('music:musician', 'music:musician_description', 'og:url'):
            self.values.setdefault(key, []).append(tags.get('content'))

    def single(self, key):
        artists = self.values.get('music:musician', [])
        names = self.values.get('music:musician_description', [])
        if len(artists) != 1 or len(names) != 1 or not names[0]:
            return
        if self.values.get('og:url') != [BASE+'track/'+key]:
            return
        artist = artists[0].removeprefix(BASE+'artist/')
        if ID.fullmatch(artist):
            return artist, names[0]


def incomplete(path):
    left = {'polka': 60, 'highlife': 40}
    seen = set()
    with path.open(encoding='utf-8-sig', newline='') as f:
        for r in csv.DictReader(f):
            if r['track_artists'] or not any(tag in r['genres'] for tag in left):
                continue
            key = r['track_id']
            if not ID.fullmatch(key) or key in seen:
                continue
            seen.add(key)
            for tag in sorted(set(literal_eval(r['genres'])) & set(left)):
                if left[tag] > 0:
                    left[tag] -= 1
                    yield tag, key
                    break


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv', type=Path)
    parser.add_argument('--out', type=Path, default=Path('.local/122/ref/credits.json'))
    parser.add_argument('--fetch', action='store_true')
    args = parser.parse_args()
    saved = json.loads(args.out.read_text()) if args.out.exists() else {}
    ids = sorted(incomplete(args.csv), key=lambda x: (x[0] != 'highlife', x[0] != 'polka'))
    for tag, key in ids:
        if key in saved:
            continue
        if not args.fetch:
            raise ValueError('Missing credit cache. Pass --fetch to look up public credits.')
        time.sleep(1.05)
        try:
            request = Request(BASE+'track/'+key, headers={'User-Agent':
                              'MusicGeneratorFidelity/1.22 (https://github.com/Garon92/MusicGenerator)'})
            with urlopen(request, timeout=15) as page:
                if page.headers.get_content_type() != 'text/html':
                    raise ValueError('Expected HTML metadata')
                head = page.read(32768).decode('utf-8', errors='ignore').split('</head>')[0]
            parser = Credit()
            parser.feed(head)
            saved[key] = parser.single(key)
        except HTTPError as exc:
            if exc.code not in (404, 410):
                raise
            saved[key] = None
        temp = args.out.with_suffix('.tmp')
        temp.write_text(json.dumps(saved))
        temp.replace(args.out)
        print(tag, len(saved), 'of', len(ids), sum(bool(k) for k in saved.values()), 'assigned', flush=True)


if __name__ == '__main__':
    main()

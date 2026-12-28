"""Look up MusicBrainz recording tags as additional sources of candidate IDs.

Only recording metadata is retrieved here. Never search titles or infer
the genre of a recording from the artist's genre.
"""
import argparse
import json
from pathlib import Path
import time
from urllib.parse import urlencode
from urllib.request import Request, urlopen
from references_fetch import LABELS, table


def load(folder, style, tag):
    dest = folder / (style + '.json')
    if not dest.exists():
        url = 'https://musicbrainz.org/ws/2/recording?' + urlencode(
            dict(query=f'tag:"{tag}"', fmt='json', limit=100))
        for attempt in range(3):
            time.sleep(1.2 + 5 * attempt)
            try:
                request = Request(url, headers={'User-Agent':
                    'MusicGeneratorFidelity/1.22 (https://github.com/Garon92/MusicGenerator)'})
                with urlopen(request, timeout=30) as f:
                    data = json.load(f)
                dest.write_text(json.dumps(data))
                break
            except (OSError, ValueError):
                if attempt == 2:
                    raise
    return json.loads(dest.read_text())['recordings']


def matching(records, tag):
    seen = set()
    for r in records:
        if r.get('video') or not 85000 <= (r.get('length') or 0) <= 600000:
            continue
        if not any(t['name'] == tag and t.get('count', 0) > 0 for t in r.get('tags', [])):
            continue
        groups = [entry['release-group']['id'] for entry in r.get('releases', [])
                  if entry.get('status') == 'Official' and entry.get('release-group', {}).get('id')]
        if not groups or groups[0] in seen:
            continue
        seen.add(groups[0])
        yield [r['id'], groups[0], 'musicbrainz']


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, default=Path('.local/122/ref'))
    parser.add_argument('styles', nargs='+')
    args = parser.parse_args()
    mapping = {r['style']: r['artist_tag'] for r in table(LABELS)}
    cache = args.out/'tags'
    cache.mkdir(exist_ok=True, parents=True)
    for k in args.styles:
        tag = mapping[k]
        rows = list(matching(load(cache, k, tag), tag))
        print(k, tag, len(rows), flush=True)

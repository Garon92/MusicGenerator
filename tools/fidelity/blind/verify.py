"""Decode the complete local or staged web gallery and verify the actual delivered pairs."""
import argparse
from collections import Counter
import csv
from hashlib import sha256
import json
from pathlib import Path
import re
import numpy as np

from build import HERE, SECONDS, case, loudness, read_clip, waveform


def verify(folder):
    with (HERE.parent/'traits.tsv').open(encoding='utf-8-sig') as f:
        rules = {row['style']: row for row in csv.DictReader(f, delimiter='\t')}
    html = (folder/'index.html').read_text(encoding='utf-8')
    data = json.loads(html.split('const gallery=', 1)[1].split('\nconst $', 1)[0])
    if len(set(data['labels'])) != 2 or Counter(row['style'] for row in data['tracks']) != Counter(rules.keys()):
        raise ValueError('Missing styles or invalid version labels')
    levels, peaks, gaps, paths, identical = [], [], [], set(), []
    for row in data['tracks']:
        style = row['style']
        if case(style) != (row['seed'], row['first']) or sorted(t['version'] for t in row['tracks']) != [0, 1]:
            raise ValueError(f'Unmatched pair {style}')
        if any(row[k] != rules[style][k] for k in ('name', 'family', 'core', 'contrast', 'avoid', 'probe')):
            raise ValueError(f'Stale description for {style}')
        fingerprints = set()
        for track in row['tracks']:
            if not re.fullmatch(r'zvuk/[0-9a-f]{20}\.mp3', track['file']):
                raise ValueError(f'Unexpected file name for {style}')
            path = folder / track['file']
            if path in paths:
                raise ValueError(f'Reused file {path}')
            paths.add(path)
            clip = read_clip(path)
            fingerprints.add(sha256(clip).hexdigest())
            levels.append(loudness(clip))
            peaks.append(float(np.max(np.abs(clip))))
            if abs(levels[-1] - track['lufs']) > .01 or peaks[-1] > .985:
                raise ValueError(f'Unexpected audio level in {path}')
            if np.max(np.abs(np.array(waveform(clip))-np.array(track['wave']))) > 1:
                raise ValueError(f'Unexpected waveform for {path}')
        if len(fingerprints) == 1:
            identical.append(style)
        gaps.append(abs(levels[-1] - levels[-2]))
        if gaps[-1] > .2:
            raise ValueError(f'Unequal loudness for {style}')
    if set((folder/'zvuk').glob('*.mp3')) != paths:
        raise ValueError('There are extra MP3 files. Use a fresh output directory.')
    return dict(pairs=len(gaps), files=len(paths), seconds=SECONDS, encoded_bytes=sum(p.stat().st_size for p in paths),
                max_sample_peak=max(peaks), max_sample_peak_dbfs=float(20*np.log10(max(peaks))),
                lufs_min=min(levels), lufs_max=max(levels), max_gap_lu=max(gaps),
                median_gap_lu=float(np.median(gaps)), identical_pairs=identical)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    print(json.dumps(verify(parser.parse_args().folder), indent=2))

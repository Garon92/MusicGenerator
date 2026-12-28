"""Common scalar descriptors for AcousticBrainz JSON and offline renders."""
import argparse
from concurrent.futures import ProcessPoolExecutor
import csv
import json
import math
from pathlib import Path
import subprocess
import tempfile

DESCRIPTORS = {
    'centroid': 'lowlevel.spectral_centroid.mean',
    'rolloff': 'lowlevel.spectral_rolloff.mean',
    'entropy': 'lowlevel.spectral_entropy.mean',
    'complexity': 'lowlevel.spectral_complexity.mean',
    'pitch': 'lowlevel.pitch_salience.mean',
    'dissonance': 'lowlevel.dissonance.mean',
    'dynamics': 'lowlevel.dynamic_complexity',
    'onsets': 'rhythm.onset_rate',
    'tempo': 'rhythm.bpm',
    'pulse': 'rhythm.bpm_histogram_first_peak_weight',
    'chordStrength': 'tonal.chords_strength.mean',
    'chordRate': 'tonal.chords_changes_rate',
    'hpcp': 'tonal.hpcp_entropy.mean',
}


def extract(read):
    values = {name: float(read(key)) for name, key in DESCRIPTORS.items()}
    for band in ['low', 'middle_low', 'middle_high', 'high']:
        energy = read('lowlevel.spectral_energyband_' + band + '.mean')
        values[band] = 10 * math.log10(max(1.e-10, energy / read('lowlevel.spectral_energy.mean')))
    if not all(map(math.isfinite, values.values())):
        raise ValueError('Non-finite descriptor')
    return {k: round(v, 7) for k, v in values.items()}


def reference_features(obj):
    def read(key):
        x = obj
        for part in key.split('.'):
            x = x[part]
        # Older AcousticBrainz extractors aggregate each histogram peak.
        if key == 'rhythm.bpm_histogram_first_peak_weight' and isinstance(x, dict):
            return x['mean']
        return x
    return extract(read)


def local_features(path):
    import essentia
    import essentia.standard as es
    essentia.log.infoActive = False
    pool, _ = es.MusicExtractor()(str(path))
    return extract(pool.__getitem__)


def render(case):
    program, cache, style, seed, duration, bank = case
    out = cache / f'{style}-{seed}.json'
    if not out.exists():
        with tempfile.TemporaryDirectory() as work:
            wav = Path(work) / 'piece.wav'
            subprocess.run([program, '--bank', bank, '--styles', style, '--seed', seed, '--sec', str(int(duration)),
                            '--out', wav], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
            record = dict(style=style, seed=seed, seconds=int(duration), features=local_features(wav))
        temp = out.with_suffix('.tmp')
        temp.write_text(json.dumps(record))
        temp.replace(out)
    return out


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('mgen', type=Path)
    parser.add_argument('--bank', type=Path, default=Path('app/src/main/assets/bank'))
    parser.add_argument('score', type=Path)
    parser.add_argument('cache', type=Path)
    parser.add_argument('--jobs', type=int, default=4)
    parser.add_argument('--count', type=int, default=10)
    parser.add_argument('--styles', nargs='+')
    args = parser.parse_args()
    args.cache.mkdir(exist_ok=True, parents=True)
    lengths = {}
    with args.score.open() as f:
        for row in csv.DictReader(f, delimiter='\t'):
            if args.styles and row['style'] not in args.styles:
                continue
            lengths[row['style'], row['seed']] = float(row['start']) + float(row['seconds'])
    seeds = sorted({int(seed) for _, seed in lengths})[:args.count]
    cases = sorted([(args.mgen, args.cache, style, seed, t, args.bank) for (style, seed), t in lengths.items()
                    if int(seed) in seeds], key=lambda x: int(x[3]))
    with ProcessPoolExecutor(args.jobs) as pool:
        for index, result in enumerate(pool.map(render, cases)):
            print(index + 1, len(cases), result, flush=True)

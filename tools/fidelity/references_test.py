"""Small synthetic checks. These tests never access the reference panel."""
import csv
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
import numpy as np

from references import (AUDIO, accuracy, control, energy, energy_to_group, paired, read_samples,
                        tempo_gap, transform)
from references_artists import pulse_representative
from references_fetch import LABELS, table


class ReferencesTest(unittest.TestCase):
    def test_octaves_preserve_pulse(self):
        for x in ([87, 174], [176, 88, 85, 180], [255, 129], [120, 122, 59, 61]):
            self.assertAlmostEqual(tempo_gap(x, np.array(x)*2), 0)
            self.assertAlmostEqual(tempo_gap(x, np.repeat(x, 3)), 0)
        self.assertAlmostEqual(tempo_gap([100], [110]), 10)
        self.assertAlmostEqual(tempo_gap([127], [65]), 100*(130/127-1))

    def test_artist_pulse_is_observed_circular_median(self):
        rng = np.random.default_rng(59)
        for x in [[87, 174], [126, 128, 132, 65], *[rng.uniform(52, 200, i) for i in range(1, 200)]]:
            phase = np.log2(x) % 1
            delta = np.abs(phase[:, None]-phase[None, :])
            cost = np.minimum(delta, 1-delta).sum(axis=1)
            self.assertAlmostEqual(cost[pulse_representative(x)], cost.min())

    def test_identical_distributions_and_exclusion(self):
        a = np.array([[0.], [1.], [5.], [8.]])
        self.assertAlmostEqual(energy(a, a[::-1]), 0)
        self.assertAlmostEqual(energy(a, np.vstack([a, a])), 0)
        self.assertGreater(energy(a, a+1), 0)
        distances = energy_to_group(a, a, True)
        for i in range(len(a)):
            self.assertAlmostEqual(distances[i], energy(a[[i]], np.delete(a, i, 0)))

    def test_chance_and_signal(self):
        ids = ('x', 'y', 'z')
        train = {s: np.full((10, 2), i) for i, s in enumerate(ids)}
        test = {s: np.full((6, 2), i) for i, s in enumerate(ids)}
        labels = {s: {'family': 'test'} for s in ids}
        signal = control(labels, 'sample', train, test, set(ids), draws=99)
        self.assertEqual(signal['balanced'], 1)
        self.assertLess(signal['p'], .05)
        for x in test.values():
            x.fill(0)
        null = control(labels, 'sample', train, test, set(ids), draws=99)
        self.assertEqual(null['p'], 1)
        self.assertEqual(accuracy('x', 'y', train, test, False), .5)

    def test_reference_eligibility_and_pairing(self):
        row = dict.fromkeys(AUDIO, 1.)
        data = {'tag': {'seed': row}}
        p = dict(source='acoustic', kind='direct', n=12, accuracy=.61)
        scale = transform([row], (AUDIO,))
        def run(new, **changes):
            return paired('tag', 'test', dict(p, **changes), [row], data, new, scale)
        self.assertEqual(run(data)['baseline'], 100)
        self.assertEqual(run(data)['delta'], 0)
        self.assertEqual(run(data, kind='proxy')['usable'], 0)
        self.assertEqual(run(data, accuracy=.55)['usable'], 0)
        self.assertEqual(run(data, source='artist')['baseline'], '')
        self.assertEqual(run({'tag': {'other': row}})['reason'], 'incomplete_pairs')

    def test_distinct_credits_across_splits(self):
        with TemporaryDirectory() as folder:
            path = Path(folder)
            with (path/'artists.tsv').open('w', newline='') as f:
                out = csv.writer(f, delimiter='\t')
                out.writerow(['style', 'split', 'id', 'artist', 'pulse_track'])
                out.writerow(['x', 'train', 'first', 'Trío', 'A'])
                out.writerow(['y', 'test', 'second', 'TRIO', 'B'])
            with self.assertRaises(ValueError):
                read_samples(path, 'artist', set())

    def test_mapping_matches_catalog(self):
        labels = list(table(LABELS))
        rules = list(table(LABELS.with_name('traits.tsv')))
        self.assertEqual(len(labels), 150)
        self.assertEqual({r['style']: r['family'] for r in labels}, {r['style']: r['family'] for r in rules})


if __name__ == '__main__':
    unittest.main()

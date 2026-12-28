"""Offline tests using artificial descriptor points and the published aggregates only."""
from collections import Counter
import csv
import json
import unittest

import numpy as np

from quartet122 import (DOC, LABELS, PILOT, VERSIONS, comparisons, coverage,
                        index, load_pilot, predict, summarize)
from references import energy


class Quartets(unittest.TestCase):
    def setUp(self):
        self.train = {k: np.full((i+6, 1), i, dtype=float) for i, k in enumerate('abcde')}
        self.sources = {v: {k: x[:2].copy() for k, x in self.train.items()} for v in VERSIONS}
        self.groups = ['abcd', 'abce']

    def test_direct_and_complete_only(self):
        rows = {'train': [1]*6, 'test': [2]*4}
        for label in ('recording', 'both'):
            self.assertEqual(coverage({'proxy': label}, rows), 'proxy')
        # A proxy for artist summaries does not affect an acoustic measurement.
        self.assertEqual(coverage({'proxy': 'artist'}, rows), 'no_complete_quartet')
        for fold in rows:
            short = {**rows, fold: rows[fold][:-1]}
            self.assertEqual(coverage({'proxy': 'none'}, short), 'insufficient')
        with self.assertRaises(ValueError):
            comparisons([], self.train, self.sources)
        with self.assertRaises(ValueError):
            comparisons(['abcc'], self.train, self.sources)

    def test_energy_and_ties(self):
        x = np.array([[.4], [1.5], [2.8]])
        p = predict(x, 'abcd', self.train)
        np.testing.assert_equal(p, [[1, 0, 0, 0], [0, .5, .5, 0], [0, 0, 0, 1]])
        np.testing.assert_equal(p, predict(x, 'dcba', self.train)[:, ::-1])
        varied = {k: np.r_[v, [[i+.6]]] for i, (k, v) in enumerate(self.train.items())}
        for sample in x:
            expected = [energy(sample[None, :], varied[k]) for k in 'abcd']
            self.assertEqual(np.argmin(expected), np.argmax(predict(sample[None, :], 'abcd', varied)))
        with self.assertRaises(ValueError):
            predict(np.array([[np.nan]]), 'abcd', self.train)

    def test_target_balance_repeats_and_pairing(self):
        # Source a has many more test observations and appears in both sets.
        # A classifier always choosing a must get exactly 25% within each set.
        self.sources['reference']['a'] = np.zeros((50, 1))
        for k in self.train:
            self.sources['reference'][k] *= 0
            self.sources['v121'][k] = np.zeros((2, 1))
            self.sources['rc1'][k] = np.array([[0.], [float('abcde'.index(k))]])
        rows, cells, scores = comparisons(self.groups + ['dcba'], self.train, self.sources)
        self.assertEqual((len(rows), len(cells), len(scores)), (2, 32, 5))
        self.assertEqual(len(scores['a']['reference']), 50)
        self.assertEqual([r['reference'] for r in rows], [.25, .25])
        # Each seed in each version must remain paired across all repeated contexts.
        q = summarize(scores, self.groups, False)
        self.assertEqual(q['reference_bootstrap_95'], [.25, .25])
        self.assertEqual(q['best_using_options_only'], .25)
        self.assertEqual(q['rc1_minus_v121'], .375)
        self.assertEqual([r['rc1_minus_v121'] for r in q['paired_by_seed'].values()], [0., .75])
        t = summarize(scores, self.groups, True)
        self.assertEqual(t['reference'], .2)
        self.assertEqual(t['best_using_options_only'], .4)
        scores['a']['v121'] = np.array([1.])
        with self.assertRaises(ValueError):
            summarize(scores, self.groups, True)

    def test_published_tables_without_local_recordings(self):
        directory = DOC / 'quartets'
        summary = json.loads((directory / 'summary.json').read_text())
        self.assertTrue(summary['exploratory_only'])
        names, options = load_pilot(PILOT, index(LABELS))
        self.assertEqual((len(names), len(options)), (150, 130))
        self.assertEqual(sum(m == 1 for m in options.values()), 116)

        def table(name):
            with (directory / (name + '.tsv')).open() as f:
                return list(csv.DictReader(f, delimiter='\t'))

        labels, contexts, cells = table('styles'), table('quartets'), table('confusion')
        self.assertEqual(Counter(r['status'] for r in labels), summary['coverage'])
        self.assertEqual(set(names), {r['style'] for r in labels})
        self.assertEqual((len(contexts), len(cells)), (50, 800))
        for v in VERSIONS:
            for row in contexts:
                q = row['choices'].split()
                self.assertIn(tuple(sorted(q)), options)
                sub = [r for r in cells if r['quartet'] == row['quartet']]
                correct = 0
                for k in q:
                    probs = {r['predicted']: float(r[v]) for r in sub if r['target'] == k}
                    self.assertEqual(set(probs), set(q))
                    self.assertAlmostEqual(sum(probs.values()), 1)
                    correct += probs[k]
                self.assertAlmostEqual(correct / 4, float(row[v]))
            self.assertAlmostEqual(np.mean([float(r[v]) for r in contexts]), summary['by_quartet'][v])
            self.assertAlmostEqual(np.mean([float(r[v]) for r in labels if r[v]]), summary['by_target'][v])


if __name__ == '__main__':
    unittest.main()

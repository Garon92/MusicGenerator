"""Small synthetic pools. Does not require calibration files, musicians or votes."""
from collections import Counter
from fractions import Fraction
from itertools import permutations
import unittest

import numpy as np
from alternatives122 import assess, design, incidence, q, GROUPS, FEATURES, load_data


class BalancedOffers(unittest.TestCase):
    def setUp(self):
        self.pools = ['abcd', 'efghi', 'jklmno']
        labels = ''.join(self.pools)
        self.neighbor = dict(zip(labels, labels[1:] + labels[:1]))
        self.owner, self.mass = design(self.pools, self.neighbor)

    def test_sixteen_features_only_and_equal_block_weights(self):
        self.assertEqual(FEATURES['count'], 16)
        self.assertEqual(FEATURES['excluded'], ['pulse'])
        self.assertEqual(tuple(map(len, GROUPS)), (4, 4, 2, 1, 5))
        self.assertEqual(GROUPS[2], ('onsets', 'tempo'))
        self.assertEqual([x for g in GROUPS for x in g],
                         [x for g in q.GROUPS for x in g if x != 'pulse'])
        # Zero training variance sets the scale to one. Each non-tempo
        # input then contributes one standardized unit. The squared sum
        # of the two circular tempo components is exactly one as well.
        base = dict.fromkeys((k for g in GROUPS for k in g), 0.)
        base['tempo'] = 120.
        unit = dict.fromkeys(base, 1.)
        unit['tempo'] = 95.
        projection = q.transform([base] * 6, GROUPS)
        point = projection([unit])[0]
        self.assertEqual(len(point), 17)
        offset = 0
        for group in GROUPS:
            block = point[offset:offset+len(group)]
            weight = np.sum(block**2) + (point[-1]**2 if 'tempo' in group else 0)
            self.assertAlmostEqual(weight, 1 / 5)
            offset += len(group)
        with self.assertRaises(ValueError):
            projection([dict(unit, onsets=float('nan'))])

    def test_unreliable_pulse_excluded_in_training_references_and_both_builds(self):
        from pathlib import Path
        from unittest.mock import patch
        base = {k: i+1. for i, k in enumerate(k for g in GROUPS for k in g)}
        sample = dict(base, tempo=123., low=14.)
        def project(pulse):
            train = [dict(base, **pulse) for _ in range(6)]
            test = [dict(sample, **pulse) for _ in range(4)]
            records = {'x': dict(train=train, test=test)}
            generated = {'x': {seed: dict(sample, **pulse) for seed in q.SEEDS}}
            with patch.object(q, 'read_samples', return_value=records), \
                 patch.object(q, 'check_renders'), \
                 patch.object(q, 'read_generated', return_value=({}, generated)):
                _, _, training, sources = load_data(Path('unused'), 'app', {'x': {'proxy':'none'}})
            return [training['x']] + [sources[name]['x'] for name in q.VERSIONS]
        expected = project({})
        self.assertEqual([x.shape for x in expected], [(6, 17), (4, 17), (2, 17), (2, 17)])
        for pulse in (float('nan'), 1e20, -1.):
            for actual, control in zip(project({'pulse':pulse}), expected):
                np.testing.assert_array_equal(actual, control)

    def test_exact_draw_with_incomplete_groups(self):
        # Exhaust the ordered permutations of the randomizer. Observing the
        # first four names determines both target and unordered offer.
        expected = Counter()
        for pool in self.pools:
            choices = list(permutations(pool, 4))
            for order in choices:
                expected[tuple(sorted(order)), order[0]] += Fraction(1, len(choices)*len(self.pools))
        for available in (set('abcdefghijklmno'), set('abcdefghjklm')):
            active = {c: w for c, w in self.mass.items() if set(c) <= available}
            stats, counts, near, weights = incidence(active, self.neighbor)
            draws = {k: w for k, w in expected.items() if set(k[0]) <= available}
            self.assertEqual(len(draws), stats['target_cases'])
            self.assertEqual(sum(draws.values()), Fraction(stats['draw_probability']))
            events = sum(w for (offer, k), w in draws.items() if self.neighbor[k] in offer)
            self.assertEqual(events/sum(draws.values()), Fraction(stats['p_neighbor_given_set_eligible']))
            for k in available:
                self.assertEqual(weights[k], sum(w for (_, t), w in draws.items() if k == t))
                self.assertEqual(near[k], sum(t == k and self.neighbor[k] in c for c, t in draws))
            self.assertEqual(near['d'], 0)
            self.assertEqual(counts['a'], 1)
        self.assertEqual(sum(self.mass.values()), 1)
        self.assertEqual(sum(active.values()), Fraction(19, 45))

    def test_disjoint_pools_and_valid_neighbors(self):
        for pools in (['abc', 'defghi', 'jklmno'], ['abcd', 'efghi', 'jklmnod'],
                      ['abcd', 'efgh', 'jklmno'], ['abcd', 'efghijk', 'lmno']):
            with self.assertRaises(ValueError):
                design(pools, self.neighbor)
        for k in ('a', 'unknown'):
            with self.assertRaises(ValueError):
                design(self.pools, {**self.neighbor, 'a': k})

    def test_unequal_pool_sizes_artist_counts_and_paired_seeds(self):
        # One set in pool 1, five in pool 2 and fifteen in pool 3.
        # All three pools must contribute one third each.
        train = {k: np.full((6+i, 1), i, dtype=float) for i, k in enumerate(self.neighbor)}
        sources = {v: {} for v in q.VERSIONS}
        for k, x in train.items():
            first = k in self.pools[0]
            target = x[0, 0]
            wrong = train[self.pools[self.owner[k]-1][0]][0, 0]
            value = target if first else wrong
            sources[q.VERSIONS[0]][k] = np.full((41 if k == 'e' else 4, 1), value)
            sources[q.VERSIONS[1]][k] = np.array([[wrong], [wrong]])
            sources[q.VERSIONS[2]][k] = np.array([[value], [target]])
        # Make 2nd and 3rd pool prototypes identical within each pool. This
        # separately tests tie handling and any advantage from option order.
        all_correct = {k: x.copy() for k, x in train.items()}
        for p in self.pools[1:]:
            for k in p:
                train[k][:] = train[p[0]][0, 0]
        stats, rows, cells, rates = assess(self.mass, self.neighbor, train, sources)
        self.assertEqual((len(rows), len(cells), len(rates)), (21, 336, 15))
        self.assertEqual(stats['classifier'], dict(reference=.5, v121=.25, candidate=.5))
        self.assertEqual(stats['artists'], 4*14+41)
        self.assertEqual(stats['songs_per_version'], 30)
        self.assertTrue(all(rates[k]['reference']==.25 for k in self.pools[1]))
        for target in self.pools[1]+self.pools[2]:
            # All cases now hit the same class within a set, and can be
            # scored independently from the first-guess success rate.
            sources[q.VERSIONS[2]][target][0] = all_correct[target][0, 0]
        stats, *_ = assess(self.mass, self.neighbor, all_correct, sources)
        self.assertEqual(stats['by_seed'][q.SEEDS[0]]['candidate'], 1.)
        self.assertEqual(stats['by_seed'][q.SEEDS[1]]['candidate'], 1.)
        for k in self.pools[0]:
            sources[q.VERSIONS[2]][k][0] = 0.
        stats, *_ = assess(self.mass, self.neighbor, all_correct, sources)
        self.assertEqual(stats['by_seed'][q.SEEDS[0]]['candidate'], .75)
        self.assertEqual(stats['by_seed'][q.SEEDS[1]]['candidate'], 1.)
        self.assertEqual(stats['classifier']['candidate'], .875)

    def test_insufficient_data_and_empty_subset_are_not_zeroes(self):
        data = dict(train=[0]*6, test=[1]*4)
        self.assertEqual(q.coverage({'proxy':'recording'}, data), 'proxy')
        self.assertEqual(q.coverage({'proxy':'none'}, dict(data, test=[1]*3)), 'insufficient')
        stats, _, _, _ = assess({}, self.neighbor, {}, {})
        self.assertEqual(stats['draw_probability'], '0')
        self.assertNotIn('classifier', stats)
        self.assertIsNone(stats['p_neighbor'])


if __name__ == '__main__':
    unittest.main()

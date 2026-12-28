"""Fresh input and cache integrity checks for follow-up recordings."""
import json
from pathlib import Path
import tempfile
import unittest

from recheck122 import DESCRIPTORS, samples


class FollowUp(unittest.TestCase):
    def setUp(self):
        cache = tempfile.TemporaryDirectory()
        self.addCleanup(cache.cleanup)
        self.root = Path(cache.name)
        audio = self.root / 'audio'
        audio.mkdir()
        self.keys = {'jungle', 'techno'}
        rows = ['style\tseed\tstart\tseconds']
        for k in sorted(self.keys):
            for i in range(4):
                seed = 975731 + 7919 * (13180+i)
                rows.append(f'{k}\t{seed}\t1.2\t8.3')
                fields = dict.fromkeys([*DESCRIPTORS,'low','middle_low','middle_high','high'], float(i))
                self.obj = dict(style=k, seed=seed, seconds=9, features=fields)
                self.path = audio/f'{k}-{seed}.json'
                self.path.write_text(json.dumps(self.obj))
        (self.root/'probe.tsv').write_text('\n'.join(rows)+'\n')

    def test_seed_order_and_batch(self):
        got = samples(self.root,self.keys,13180)
        for k in self.keys:
            self.assertEqual([x['onsets'] for x in got[k]], list(range(4)))
        with self.assertRaisesRegex(ValueError, 'score inputs'):
            samples(self.root,self.keys)

    def test_bad_cache(self):
        for bad in [dict(features={}), dict(features=dict(self.obj['features'], low=float('nan'))),
                    dict(seconds=8), dict(seed=1), dict(style='pop')]:
            self.path.write_text(json.dumps(dict(self.obj,**bad)))
            with self.assertRaises(ValueError):
                samples(self.root, self.keys, 13180)
        self.path.unlink()
        with self.assertRaisesRegex(ValueError,'Missing follow-up'):
            samples(self.root,self.keys,13180)

    def test_duplicate(self):
        self.path.with_name('again.json').write_text(self.path.read_text())
        with self.assertRaisesRegex(ValueError,'duplicate'):
            samples(self.root,self.keys,13180)


if __name__ == '__main__':
    unittest.main()

"""Small deterministic tests without reference files or an installed synthesizer."""
from itertools import combinations
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

import numpy as np
from calibration import audio_scores, calibrated, check_renders, pair_control, energy
from studio import response, fit


class Calibration(unittest.TestCase):
    def setUp(self):
        random = np.random.default_rng(42)
        self.train = random.standard_normal((10,18))
        self.test = random.standard_normal((6,18))

    def test_real_pairs(self):
        full = [energy(self.train[[i,j]],self.test) for i,j in combinations(range(10),2)]
        np.testing.assert_allclose(pair_control(self.train,self.test),full)
        values,limit = calibrated(self.train,self.test,self.train[:2],self.train[:2])
        self.assertAlmostEqual(values[0],full[0]/np.median(full),5)
        self.assertEqual(values[0],values[1])
        self.assertGreater(limit,1)
        for a,b in [(self.train[:5],self.test),(self.train,self.test[:3])]:
            with self.assertRaises(ValueError):
                pair_control(a,b)

    def test_coverage(self):
        counts=dict(artist_train=30,artist_test=20,acoustic_train=10,acoustic_test=6,
                    total=66,direct=66)
        rates={'train':{'x':.6},'test':{'x':.54}}
        matrix={'train':{'x':self.train},'test':{'x':self.test}}
        row=dict(counts)
        audio_scores({'x':{'proxy':'none'}},rates,'x',row,matrix,self.train[:2],self.train[2:4])
        self.assertEqual(counts,{k:row[k] for k in counts})
        self.assertEqual(row['audio_status'],'selected')
        self.assertEqual(row['neighbor_test'],.54)
        for proxy,reason in [('recording','proxy'),('both','proxy'),('none','insufficient')]:
            row={}
            audio_scores({'x':{'proxy':proxy}},rates,'x',row,{'train':{},'test':{}},None,None)
            self.assertEqual(row,{'audio_status':reason})

    def test_duration_and_missing(self):
        with TemporaryDirectory() as tmp:
            d=Path(tmp)
            (d/'audio').mkdir()
            (d/'probe.tsv').write_text('style\tseed\tstart\tseconds\nx\t4222521\t2.1\t2.99\nx\t4230440\t3\t2.5\n')
            def render(seed,t):
                (d/'audio'/f'{seed}.json').write_text(json.dumps(dict(style='x',seed=seed,seconds=t)))
            render(4222521,5)
            with self.assertRaises(ValueError):
                check_renders(d,['x'])
            render(4230440,4)
            with self.assertRaises(ValueError):
                check_renders(d,['x'])
            render(4230440,5)
            check_renders(d,['x'])

    def test_shelf_direction_and_restraint(self):
        grid=np.array([[0,0,0],[1,0,0],[0,0,1],[0,2,0]])
        power=response(grid)
        np.testing.assert_allclose(power[0],1)
        self.assertGreater(power[1,0],power[1,3])
        self.assertGreater(power[2,3],power[2,0])
        self.assertEqual(np.argmax(power[3]),2)
        same=np.full((2,4),10*np.log10(.25))
        np.testing.assert_equal(fit(same,same,grid,power),grid[0])


if __name__=='__main__':
    unittest.main()

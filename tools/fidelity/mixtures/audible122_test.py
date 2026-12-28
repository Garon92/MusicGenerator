"""Synthetic offline controls, independent of engine builds or audio files."""
import unittest
import numpy as np
from audible122 import BLOCKS, FIELDS, RATE, RHYTHM, evaluate, features, project


class AudioControls(unittest.TestCase):
    def setUp(self):
        # Five equal steps. Pure endpoints are identical across folds.
        self.grid=np.broadcast_to(np.linspace(0,1,5)[None,:,None],(5,5,len(FIELDS))).copy()

    def test_scale_and_centroids_omit_whole_held_song_and_all_other_mixtures(self):
        x=self.grid
        x[0,0,:]=.25
        x[0,-1,:]=2.
        rng=np.random.default_rng(42)
        x[1:,1:4,:]=rng.normal(1000,5000,size=x[1:,1:4,:].shape)
        # Alter the excluded endpoints unequally in two coordinates. If they
        # leak into the scaling, the expected 1/16 projections will fail.
        x[0,0,0]+=64.
        pos,off,steps=project(x,0,BLOCKS['joint'])
        np.testing.assert_allclose(pos,[.25+64/16,.25,.5,.75,2.])
        np.testing.assert_allclose(off[1:],0,atol=1e-12)
        self.assertGreater(off[0],1.)
        np.testing.assert_allclose(steps[1:],[.25,.25,1.25])
        x[1:,0,:]=x[1:,4,:]
        with self.assertRaises(ValueError):
            project(x,0,BLOCKS['joint'])

    def test_pure_control_asymmetry_and_perpendicular_change(self):
        for i in range(5):
            self.grid[i,1:4,:len(RHYTHM)]=[.1]
            self.grid[i,1:4,len(RHYTHM):]=[.9]
        _,summary=evaluate({},range(5),self.grid)
        joint,rhythm,spectrum=summary
        self.assertEqual((joint['pureAccuracy'],joint['pureOrdered']),(1,5))
        self.assertEqual((joint['median25'],joint['median50'],joint['median75']),(.5,.5,.5))
        self.assertEqual((rhythm['allLeft'],spectrum['allRight']),(5,5))
        self.assertEqual(joint['closerRight50'],2.5)
        self.assertGreater(project(self.grid,0,BLOCKS['joint'])[1][2],.1)
        with self.assertRaises(ValueError):
            evaluate({},[1]*5,self.grid)

    def test_gain_and_channel_permutation(self):
        t=np.arange(20*RATE)/RATE
        left=np.sin(2*np.pi*133*t)*np.exp(-30*(t%.27))
        right=np.sin(2*np.pi*1107*t)*np.exp(-60*(t%.19))
        x=np.column_stack([left,right])
        a=features(x)
        np.testing.assert_allclose(a,features(x[:,::-1]*.03125),rtol=1e-8,atol=1e-8)
        self.assertTrue(np.all(np.isfinite(a)))
        with self.assertRaises(ValueError):
            features(0*x)

    def test_bad_classifier_is_visible_even_with_clean_endpoints_in_training(self):
        self.grid[0]=self.grid[0,::-1].copy()
        _,summary=evaluate({},range(5),self.grid)
        for group in summary:
            self.assertEqual(group['pureAccuracy'],.8)
            self.assertEqual(group['pureOrdered'],4)
            self.assertEqual(group['middleForward'],4)


if __name__=='__main__':
    unittest.main()

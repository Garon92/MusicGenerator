"""Small score and artist fixtures. No re-rendering or release files."""
from pathlib import Path
import tempfile
import unittest

from measure import save
from timbre122 import reference, scores, summarize


class Timbre(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.score = Path(tmp.name)/'counts.tsv'
        self.probe = Path(tmp.name)/'probe.tsv'
        self.rows = [dict(style='a',seed=1,bars=6,triple=3,pitched=10,acoustic=10),
                     dict(style='a',seed=2,bars=3,triple=0,pitched=50,acoustic=0)]
        save(self.probe,[dict(style='a',seed=i,bars=3,attacks=n+7,kit=7)
                         for i,n in [(1,4),(1,6),(2,50)]])
        self.artist = [dict(acousticness=v,time_signature=m)
                       for v,m in zip([0.,.4,.6,.7],[3.,3.5,4.,4.])]

    def read(self,rows):
        save(self.score,rows)
        return scores(self.score,self.probe,{'a'},('1','2'))

    def test_equal_song_weights(self):
        self.assertEqual(self.read(self.rows),{'a':(.5,.25)})

    def test_bad_counts(self):
        for change in (dict(bars=7),dict(pitched=11),dict(acoustic=11),dict(triple=-1),dict(seed=3)):
            with self.subTest(change=change), self.assertRaises(ValueError):
                self.read([dict(self.rows[0],**change),self.rows[1]])

    def test_incomplete_or_duplicate(self):
        for rows in (self.rows[:1],self.rows+self.rows):
            with self.assertRaises(ValueError):
                self.read(rows)

    def test_only_test_artists(self):
        sample = dict(test=self.artist,train=[dict(acousticness=1,time_signature=3)]*50)
        self.assertEqual(reference(dict(proxy='recording'),sample),('direct',.5,.25))

    def test_no_substitute(self):
        self.assertEqual(reference(dict(proxy='artist'),dict(test=self.artist)),('proxy','',''))
        self.assertEqual(reference(dict(proxy='both'),dict(test=self.artist)),('proxy','',''))
        self.assertEqual(reference(dict(proxy='none'),{}),('missing','',''))
        self.assertEqual(reference(dict(proxy='none'),dict(test=self.artist[:3]))[0],'insufficient')

    def test_invalid_values(self):
        for change in (dict(acousticness=-.1),dict(acousticness=float('nan')),dict(time_signature=0)):
            with self.assertRaises(ValueError):
                reference(dict(proxy='none'),dict(test=[dict(self.artist[0],**change)]))

    def test_spearman_and_constant(self):
        rows = [dict(family='a' if i<4 else 'b',ref=i,new_measure=i*i,old_measure=1)
                for i in range(10)]
        x = summarize(rows,'measure','ref')
        self.assertEqual(x['old'],dict(status='constant'))
        self.assertEqual(x['new']['rho'],1.)
        self.assertGreater(x['new']['family']['mean'],x['new']['global']['mean'])


if __name__=='__main__':
    unittest.main()

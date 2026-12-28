"""Small offline fixtures for the duration-weighted score audit."""
from pathlib import Path
import tempfile
import unittest

from tempo122 import check_calibration, control, quantiles, reference, tempo_gap, tempos


class ScoreTempo(unittest.TestCase):
    def setUp(self):
        tree = tempfile.TemporaryDirectory()
        self.addCleanup(tree.cleanup)
        self.path = Path(tree.name)/'probe.tsv'
        self.header = 'style\tseed\tsection\tstart\tseconds\tbars\tbpm\tkicks\n'
        self.first = 's\t975731\ti\t0\t1\t1\t120\t0\ns\t975731\ta\t1\t3\t1\t80\t0\n'
        self.second = 's\t983650\tb\t0\t90\t1\t110\t0\n'

    def test_equal_song_weight_after_duration_weighting(self):
        self.path.write_text(self.header+self.first+self.second)
        sample = tempos(self.path, {'s'}, 0, 2)['s']
        self.assertEqual(sample, [90.,110.])
        row = {}
        quantiles(row,'new',sample)
        self.assertEqual(row, {'new_bpm_p10':92., 'new_bpm_p50':100., 'new_bpm_p90':108.})

    def test_bad_sections_and_seeds(self):
        for body in (self.first, self.first+self.second+self.first,
                     self.first+self.second.replace('110','nan'),
                     self.first+self.second.replace('110','-70'),
                     self.first.replace('a\t1','a\t0')+self.second,
                     self.first+self.second.replace('983650','991569')):
            with self.subTest(body=body), self.assertRaises(ValueError):
                self.path.write_text(self.header+body)
                tempos(self.path, {'s'}, 0, 2)

    def test_octave_only_for_distance(self):
        self.assertAlmostEqual(tempo_gap([80,90], [160,180]),0.)
        self.assertAlmostEqual(tempo_gap([100], [110]),10.)


class SampleSelection(unittest.TestCase):
    def setUp(self):
        self.labels = dict(style='s', proxy='none', artist_tag='solo', recording_tag='duet')
        self.sources = {name:{'s':dict(train=[dict(tempo=40)],test=[dict(tempo=bpm)]*4)}
                        for name,bpm in [('artist',120),('acoustic',130)]}

    def test_priority_and_proxy(self):
        self.assertEqual(reference(self.labels,self.sources), ('direct','artist','solo',[120.]*4))
        self.labels['proxy']='artist'
        self.assertEqual(reference(self.labels,self.sources), ('direct','acoustic','duet',[130.]*4))
        self.labels['proxy']='both'
        self.assertEqual(reference(self.labels,self.sources), ('proxy','artist','solo',[120.]*4))
        self.sources['artist']['s']['test'].pop()
        self.assertEqual(reference(self.labels,self.sources), ('proxy','acoustic','duet',[130.]*4))
        self.sources['acoustic']['s']['test'].pop()
        with self.assertRaises(ValueError):
            reference(self.labels,self.sources)

    def test_nonfinite_reference_is_not_a_fallback(self):
        self.sources['artist']['s']['test'][0]['tempo']='inf'
        with self.assertRaises(ValueError):
            reference(self.labels,self.sources)

    def test_check_published_split(self):
        row = dict(style='s',kind='direct',source='artist',fresh_gap_old=3.,fresh_gap_new=4.)
        published = dict(bpm_source='artist',bpm_old='3',bpm_new='4')
        check_calibration(row,published)
        for key in ('bpm_source','bpm_old','bpm_new'):
            with self.assertRaises(ValueError):
                check_calibration(row,{**published,key:'5'})
        row['kind']='proxy'
        with self.assertRaises(ValueError):
            check_calibration(row,published)
        check_calibration(row,dict.fromkeys(published,''))

    def test_negative_control_keeps_source_and_family(self):
        rows = [dict(style=k,kind='direct',source='artist',family='f',
                     pooled_gap_old=0.,pooled_gap_new=0.) for k in 'abcde']
        rows[2]['kind']='proxy'
        rows[3]['source']='acoustic'
        rows[4]['family']='g'
        samples = {k:[v] for k,v in zip('abcde',[100,110,110,100,100])}
        data = control(rows,dict(old=samples,new=samples),samples)
        self.assertEqual(data['styles'],2)
        self.assertEqual(data['comparisons'],2)
        self.assertEqual(data['excluded_singletons'],['d','e'])
        self.assertEqual(data['new']['advantage'],10.)
        self.assertEqual(rows[2]['other_gap_new'],'')


if __name__ == '__main__':
    unittest.main()

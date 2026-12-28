"""Synthetic validation, no access to the release cache."""
import json
from pathlib import Path
import tempfile
import unittest

import numpy as np
from association122 import (FEATURES, SCALARS, SEEDS, WEIGHTS, correlations, coverage,
                            describe, permutations, placement, ranks, render_data, retrieve)
from measure import save


def point(n):
    return dict.fromkeys(SCALARS,n) | dict(tempo=75+n)


class Association(unittest.TestCase):
    def test_octaves_medians_and_pulse(self):
        rows = [point(i) for i in [3,0,50]]
        doubled = [dict(r,tempo=2*r['tempo'],pulse='unusable') for r in rows]
        np.testing.assert_allclose(describe(rows),describe(doubled),atol=1e-13)
        np.testing.assert_equal(describe(rows)[:-2],np.full(len(SCALARS),3.))
        self.assertNotIn('pulse',FEATURES)
        self.assertEqual(WEIGHTS.sum(),16)
        with self.assertRaises(ValueError):
            describe([dict(rows[0],tempo=0)])

    def test_tied_ranks(self):
        values = np.array([[1,4],[1,1],[9,0.]])
        x = ranks(values)
        np.testing.assert_allclose(x[:,0],np.array([-1,-1,2])/np.sqrt(6))
        self.assertAlmostEqual(float(x[:,0]@x[:,1]),-np.sqrt(.75))
        for bad in (np.ones((4,1)),np.array([[3],[np.nan]])):
            with self.assertRaises(ValueError):
                ranks(bad)

    def test_whole_style_permutation(self):
        families = np.array(['X','Y','Y','Z','X','X'])
        for within in (False,True):
            order = permutations(families,within,49)
            np.testing.assert_equal(order,permutations(families,within,49))
            np.testing.assert_equal(np.sort(order,axis=1),np.tile(np.arange(6),(50,1)))
            np.testing.assert_equal(order[0],np.arange(6))
            self.assertEqual(bool((families[order]==families).all()),within)

    def test_opposite_and_identical_profiles(self):
        data = np.repeat(np.arange(12)[:,None],len(FEATURES),axis=1)
        features,tests = correlations(dict(base=-data,candidate=data,test=data),np.repeat(['x','y'],6))
        self.assertTrue(all(r['base']==-1 and r['candidate']==1 for r in features))
        self.assertEqual([r['mean_rho'] for r in tests],[-1,1,-1,1])
        self.assertEqual([r['p_upper'] for r in tests],[1,.001,1,.001])
        self.assertGreater(tests[-1]['null_mean'],tests[1]['null_mean'])

    def test_rank_with_tied_rival_and_singleton(self):
        scores = dict(a=2.,b=2.,c=1.,d=3.)
        self.assertEqual(placement(scores,'a',scores),(2.5,.5,'c'))
        self.assertEqual(placement(scores,'a',['a']),('','',''))

    def test_coverage_and_nearest(self):
        labels = {s:dict(family='f' if s!='c' else 'g',proxy='recording' if s=='p' else 'none')
                  for s in 'mabcpi'}
        sizes = dict(m=(0,0),a=(6,4),b=(8,5),c=(6,5),p=(9,5),i=(6,3))
        samples = {s:dict(train=[point(i)]*n,test=[point(i)]*m) for i,(s,(n,m)) in enumerate(sizes.items())}
        counts = {s:dict(acoustic_train=n,acoustic_test=m) for s,(n,m) in sizes.items()}
        rows = coverage(labels,samples,counts)
        self.assertEqual([r['status'] for r in rows],['missing']+['direct']*3+['proxy','insufficient'])
        ids = list('abc')
        groups = {f:{s:samples[s][f] for s in ids} for f in ('train','test')}
        groups['base'] = {s:groups['train'][t][:2] for s,t in zip(ids,'bac')}
        groups['candidate'] = {s:groups['train'][s][:2] for s in ids}
        missing,a,b,c,*_ = retrieve(rows,groups,ids)
        self.assertEqual(missing['candidate_all_rank'],'')
        self.assertEqual(c['candidate_family_rank'],'')
        self.assertEqual(a['base_all_nearest_other'],'b')
        self.assertEqual(a['candidate_all_rank'],1)
        self.assertEqual(b['base_family_rank'],2)
        counts['a']['acoustic_train'] += 1
        with self.assertRaisesRegex(ValueError,'counts'):
            coverage(labels,samples,counts)

    def test_paired_renders(self):
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)
            (d/'audio').mkdir()
            save(d/'probe.tsv',[dict(style='a',seed=s,start=0,seconds=12,bpm=120) for s in SEEDS])
            for s in SEEDS:
                path = d/'audio'/f'a-{s}.json'
                path.write_text(json.dumps(dict(style='a',seed=s,seconds=12,features=point(0))))
            groups,_ = render_data(d,{'a'})
            self.assertEqual(len(groups['a']),2)
            path.unlink()
            with self.assertRaisesRegex(ValueError,'Missing'):
                render_data(d,{'a'})


if __name__=='__main__':
    unittest.main()

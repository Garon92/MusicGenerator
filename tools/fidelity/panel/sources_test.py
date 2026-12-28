"""Counts below are artificial. No published or local listener data needed."""
import json
import random
import unittest
from sources import check_sources
from evaluate import FIELDS, summarize, weighted


def validate(row):
    check_sources(row,'candidate',FIELDS,weighted)


class AnonymousTotals(unittest.TestCase):
    def row(self,sources,correct,rate,balanced):
        row={'candidate_votes':3, 'candidate_rated':2, 'candidate_examples':2,
             'candidate_correct':correct, 'candidate_recognition':rate,
             'candidate_balanced_recognition':balanced, 'candidate_score':92,
             'candidate_balanced_score':92, 'candidate_sources':json.dumps(sources)}
        for p in ('','balanced_'):
            row.update({p+f:92 for f in FIELDS})
        return row

    def test_partial(self):
        src=[[1,1,0,*[0]*7],[2,1,2,*[184]*7]]
        row=self.row(src,2,2/3,.75)
        validate(row)
        for k,bad in [('candidate_balanced_recognition',1),('candidate_correct',1),
                      ('candidate_score',93),('candidate_rated',3),('balanced_form',93),
                      ('candidate_sources',''),('candidate_examples',1),('tone','nan')]:
            with self.subTest(k=k), self.assertRaises(ValueError):
                validate({**row,k:bad})
        for i,x in [(0,True),(1,2),(2,1),(3,-1),(4,1),(6,2.4)]:
            s=[*src[0]]
            s[i]=x
            with self.assertRaises(ValueError):
                validate(self.row([s,src[1]],2,2/3,.75))

    def test_equal_totals_different_distribution(self):
        # Both tests have 2/3 correct, one possible split is 1/1 + 1/2,
        # the other 0/1 + 2/2. Neither split gives a perfect score.
        src=[[1,0,0,*[0]*7],[2,2,2,*[184]*7]]
        validate(self.row(src,2,2/3,.5))
        with self.assertRaises(ValueError):
            validate(self.row(src,2,2/3,.75))

    def test_independent_reconstruction(self):
        rng=random.Random(2223)
        for n in range(1,151):
            s=summarize([(str(rng.randrange(9)),rng.random()<.9,
                          [rng.randrange(101) for _ in FIELDS]) for _ in range(n)])
            row={'candidate_'+k:s[k] for k in ('correct','recognition','balanced_recognition','score','balanced_score','rated')}
            row.update(candidate_votes=n,candidate_examples=s['clips'],candidate_sources=json.dumps(s['sources']))
            for p in ('','balanced_'):
                row.update({p+f:x for f,x in s[p+'ratings'].items()})
            validate(row)


if __name__=='__main__':
    unittest.main()

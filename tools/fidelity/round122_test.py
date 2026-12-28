"""Small synthetic fixtures for the paired audio diagnostic."""
import json
from pathlib import Path
import tempfile
import unittest

import numpy as np
from calibration import AXES, calibrated
from round122 import COUNT, DESCRIPTORS, RENDERS, START, TARGETS, distances, inspect_run


class Study(unittest.TestCase):
    def test_bad_rows(self):
        with tempfile.TemporaryDirectory() as tmp:
            d=Path(tmp)
            (d/'audio').mkdir()
            (d/'rank.tsv').write_text('style\n'+''.join(k+'\n' for k in TARGETS))
            data=[(k,975731+7919*i) for k in TARGETS for i in range(START,START+COUNT)]
            (d/'probe.tsv').write_text('style\tseed\tstart\tseconds\n'+
                ''.join(f'{k}\t{s}\t1.2\t8.1\n' for k,s in data))
            (d/'songs.tsv').write_text('style\tseed\tcore\tclean\n'+
                ''.join(f'{k}\t{s}\t1\t1\n' for k,s in data))
            features=dict.fromkeys([*DESCRIPTORS,'low','middle_low','middle_high','high'],1.)
            for k,s in data:
                if s<975731+7919*(START+RENDERS):
                    item=dict(style=k,seed=s,features=features,seconds=9)
                    path=d/'audio'/f'{k}-{s}.json'
                    path.write_text(json.dumps(item))
            self.assertEqual(len(inspect_run(d,set(TARGETS))[2]),7)
            for bad in (dict(seconds=8),dict(seed=7),dict(features={}),dict(style='guitar')):
                path.write_text(json.dumps(dict(item,**bad)))
                with self.assertRaises(ValueError):
                    inspect_run(d,set(TARGETS))
            path.unlink()
            with self.assertRaisesRegex(ValueError,'Missing'):
                inspect_run(d,set(TARGETS))

    def test_pairs_and_calibration(self):
        rng=np.random.default_rng(413)
        a,b,c=rng.normal(size=(3,RENDERS,18))
        arrays=dict(base=c+25,rc=c,trial=c.copy())
        arrays['trial'][0:2]+=25
        limits={}
        for key,dims in {'relative':list(range(18)),**AXES}.items():
            limits[key+'_p95']=calibrated(a[:,dims],b[:,dims],c[:2,dims],c[:2,dims])[1]
        r,pairs=distances(a,b,arrays,limits)
        self.assertEqual(len(pairs['trial']),6)
        self.assertEqual(r['closer_than_rc'],0)
        self.assertEqual(r['closer_than_base'],5)
        limits['rhythm_p95']+=.01
        with self.assertRaisesRegex(ValueError,'calibration'):
            distances(a,b,arrays,limits)


if __name__=='__main__':
    unittest.main()

"""Small synthetic caches for both acoustic comparison profiles."""
from contextlib import redirect_stdout
import hashlib
from io import StringIO
import json
from pathlib import Path
import tempfile
import unittest

import numpy as np
from calibration import AXES, calibrated
from contrast122 import FIELDS, STYLES, extract, run
from inputs import fileset
from measure import save
from references import LABELS, evaluate, read_samples, table
from report import index


class Contrast(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = root = Path(tmp.name)
        self.ref, self.measure, self.out = root/'ref',root/'limits',root/'results'
        self.folder = root/'recordings/base-0'
        self.path = self.folder/'audio/flamenco-975731.json'
        for name,value in [('base',40.),('candidate',2.)]:
            build, folder = root/name,root/'recordings'/f'{name}-0'
            build.mkdir()
            (folder/'audio').mkdir(parents=True)
            for binary in ('mgen','probe'):
                (build/binary).write_text(name+binary)
            (folder/'hash').write_text(''.join(hashlib.sha256((build/b).read_bytes()).hexdigest()+'\n'
                                               for b in ('mgen','probe')))
            sections = []
            for style in STYLES:
                for seed in ('975731',983650):
                    sections.extend(dict(style=style,seed=seed,start=t,seconds=4.8) for t in (0,4.8))
                    row = dict(style=style,seed=seed,seconds=9,features=dict.fromkeys(FIELDS,value))
                    (folder/'audio'/f'{style}-{seed}.json').write_text(json.dumps(row))
            save(folder/'probe.tsv',sections)

    def freeze(self):
        self.ref.mkdir()
        rng = np.random.default_rng(515)
        rows = []
        for style in STYLES:
            for i in range(10):
                tag = style+str(i)
                rows.append(dict(style=style,split='train' if i<6 else 'test',artist=tag,
                                 recording_mbid='r'+tag,artist_mbid='a'+tag,release_mbid='l'+tag,
                                 **dict(zip(FIELDS,rng.uniform(1,3,len(FIELDS))))))
        save(self.ref/'acoustic.tsv',rows)
        for file in ('artists.tsv','counts.tsv'):
            (self.ref/file).touch()
        artifacts = dict(reference=fileset(self.ref,self.ref.iterdir()),
                         new_renderer=extract(self.root,'base',0,2)[1]['renderer'])
        artists = read_samples(self.ref,'acoustic',set())
        for profile in ('comparable16','legacy17'):
            folder = self.measure if profile=='comparable16' else self.measure/profile
            folder.mkdir()
            (folder/'calibration.json').write_text(json.dumps(dict(profile=profile,artifacts=artifacts)))
            _,sets,_,_ = evaluate(index(LABELS),'acoustic',artists,True,omit_pulse=profile=='comparable16')
            limits = []
            for k in STYLES:
                row = dict(style=k)
                for metric,dims in {'relative':list(range(18)),**AXES}.items():
                    a,b = sets['train'][k][:,dims],sets['test'][k][:,dims]
                    row[metric+'_p95'] = calibrated(a,b,a[:2],a[:2])[1]
                limits.append(row)
            save(folder/'calibration.tsv',limits)

    def compare(self, *versions):
        with redirect_stdout(StringIO()):
            run(self.root,self.measure,self.out,versions or ('base','candidate'),0,2)

    def test_both_profiles(self):
        self.freeze()
        self.compare()
        rows = list(table(self.out/'distance.tsv'))
        self.assertEqual(len(rows),2*len(STYLES)*(1+len(AXES)))
        self.assertEqual({r['profile'] for r in rows},{'comparable16','legacy17'})
        for row in rows:
            if row['axis']=='relative':
                self.assertLess(float(row['candidate']),float(row['base']))
                self.assertEqual(row['candidate_closer'],'1')
        self.assertEqual(len(list(table(self.out/'pairs.tsv'))),len(rows))
        self.assertEqual(len(list(table(self.out/'descriptors.tsv'))),len(FIELDS)*len(STYLES))
        self.assertEqual(json.loads((self.out/'inputs.json').read_text())['count'],2)

    def test_bad_labels(self):
        for names in [('base',),('candidate','base'),('base','base'),('base','axis'),('base','../x')]:
            with self.subTest(names=names), self.assertRaisesRegex(ValueError,'base first'):
                self.compare(*names)

    def test_bad_batch(self):
        for n in (1,3,4):
            with self.assertRaises(ValueError):
                extract(self.root,'base',0,n)
        probe = self.folder/'probe.tsv'
        probe.write_text(probe.read_text()+probe.read_text().splitlines()[-1]+'\n')
        with self.assertRaisesRegex(ValueError,'sections'):
            extract(self.root,'base',0,2)

    def test_bad_record(self):
        record = json.loads(self.path.read_text())
        cases = [dict(seconds=8),dict(style='other'),dict(seed=975731.),dict(seed='0975731'),dict(features={})]
        cases += [dict(features=dict(record['features'],tempo=v))
                  for v in (0,None,True,'92',float('nan'),float('inf'))]
        for change in cases:
            self.path.write_text(json.dumps(dict(record,**change)))
            with self.subTest(change=change), self.assertRaises(ValueError):
                extract(self.root,'base',0,2)
        self.path.unlink()
        with self.assertRaisesRegex(ValueError,'Missing paired'):
            extract(self.root,'base',0,2)

    def test_mismatched_hash(self):
        (self.root/'base/mgen').write_text('modified')
        with self.assertRaisesRegex(ValueError,'Wrong generator'):
            extract(self.root,'base',0,2)

    def test_mismatched_reference_or_renderer(self):
        self.freeze()
        for path in (self.ref/'counts.tsv',self.root/'base/app/src/main/assets/bank/test.mgi'):
            path.parent.mkdir(parents=True,exist_ok=True)
            path.write_text('modified')
            with self.assertRaisesRegex(ValueError,'Mismatched reference or baseline'):
                self.compare()
            path.write_text('')
        self.assertFalse(self.out.exists())

    def test_bad_calibration(self):
        self.freeze()
        path = self.measure/'legacy17/calibration.tsv'
        rows = list(table(path))
        for bad in ('nan',0):
            rows[0]['rhythm_p95'] = bad
            save(path,rows)
            with self.assertRaisesRegex(ValueError,'artist calibration'):
                self.compare()
        self.assertFalse(self.out.exists())


if __name__=='__main__':
    unittest.main()

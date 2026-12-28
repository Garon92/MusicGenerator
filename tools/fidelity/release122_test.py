"""Public verification must reject missing styles, stale inputs and bad math."""
import csv
import json
from pathlib import Path
import shutil
import tempfile
import unittest

from release122 import OUT, check_arrangements, correlation, index, rho, scores, verify


class Release(unittest.TestCase):
    def test_midrank(self):
        self.assertAlmostEqual(rho([1,1,3],[2,1,3]),3**.5/2)
        self.assertAlmostEqual(rho([1,3,7],[20,10,5]),-1)
        for xs in ([1,1],[1,float('nan')],[1,float('inf')]):
            with self.assertRaises(ValueError):
                rho(xs,[0,1])

    def test_bad_profile(self):
        with tempfile.TemporaryDirectory() as tmp:
            src=Path(tmp)/'association'
            shutil.copytree(OUT/'association',src)
            direct={k for k,r in index(src/'styles.tsv').items() if r['status']=='direct'}
            path=src/'features.tsv'
            rows=list(csv.reader(path.read_text().splitlines(),delimiter='\t'))
            rows[1][3]='1.2'
            with path.open('w') as f:
                csv.writer(f,delimiter='\t').writerows(rows)
            with self.assertRaisesRegex(ValueError,'Incorrect correlation'):
                correlation(src,direct)

    def test_missing_batch(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            data=index(OUT/'calibration.tsv')
            path=root/'scores.tsv'
            path.write_text('\n'.join((OUT/'scores.tsv').read_text().splitlines()[:-1]))
            with self.assertRaisesRegex(ValueError,'number of score'):
                scores(root,set(data),data)

    def test_reuse(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            labels=set(index(OUT/'calibration.tsv'))
            path=root/'arrangement.tsv'
            shutil.copyfile(OUT/path.name,path)
            sources=json.loads((OUT/'score-inputs.json').read_text())
            sources['reused_descriptors']+=1
            (root/'score-inputs.json').write_text(json.dumps(sources))
            with self.assertRaisesRegex(ValueError,'reuse count'):
                check_arrangements(root,labels)
            data=path.read_text()
            path.write_text(data.replace(data.splitlines()[1].split('\t')[-1],'bad'))
            with self.assertRaisesRegex(ValueError,'digest'):
                check_arrangements(root,labels)

    def test_change_after_measurement(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder=Path(tmp)/'results'
            shutil.copytree(OUT,folder)
            with (folder/'legacy17/calibration.tsv').open('a') as f:
                f.write(' ')
            with self.assertRaisesRegex(ValueError,'have changed'):
                verify(folder)


if __name__=='__main__':
    unittest.main()

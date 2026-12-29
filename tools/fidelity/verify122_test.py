"""Artificial ratings only, used in memory or a disposable test directory."""
import csv
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest import mock

from verify122 import FIELDS, ROOT, WEIGHTS, evidence, group_result, index, verify
from evaluate import summarize, verdict


class ListeningRelease(unittest.TestCase):
    def test_equal_composition_weight(self):
        many = [('one', True, [100]*7)] * 199
        good = summarize(many + [('two', True, [100]*7)])
        # The pooled vote passes. The second song still matters.
        weak = summarize(many + [('two', True, [0]*7)])
        missed = summarize(many + [('two', False, [100]*7)])
        self.assertGreater(weak['score'], 95)
        self.assertEqual(weak['balanced_score'], 50)
        self.assertGreater(missed['interval'][0], .95)
        for a,b in [(weak, good), (missed, good), (good, missed)]:
            self.assertEqual(verdict(a,b), 'unbalanced_examples')
        self.assertEqual(verdict(good, good), 'observed_target')

    def test_reconstruct(self):
        row = dict(candidate_votes=100, candidate_rated=100, candidate_examples=2, candidate_correct=100,
                   candidate_recognition=1, candidate_balanced_recognition=1,
                   candidate_score=95, candidate_balanced_score=95,
                   candidate_sources=json.dumps([[50,50,50]+[4750]*7]*2))
        for field in FIELDS:
            row[field] = row['balanced_'+field] = 95
        self.assertEqual(group_result(row, 'candidate')['score'], 95)
        for key,bad in [('candidate_score',97), ('form',84), ('balanced_groove','nan'),
                        ('candidate_balanced_score',96), ('candidate_correct',88),
                        ('candidate_recognition',.8), ('candidate_examples',101), ('candidate_rated',101)]:
            with self.assertRaises(ValueError):
                group_result(dict(row, **{key:bad}), 'candidate')

    def test_unfinished_ratings(self):
        row = dict(reference_votes=100, reference_examples=2, reference_correct=100,
                   reference_recognition=1, reference_balanced_recognition=1, reference_rated=99,
                   reference_score=95, reference_sources=json.dumps([[50,50,50]+[4750]*7,[50,50,49]+[4655]*7]))
        partial = group_result(row, 'reference')
        top = summarize([(i//50, True, [100]*7) for i in range(100)])
        self.assertEqual(verdict(top, partial), 'incomplete_ratings')
        self.assertEqual(verdict(top, top, partial), 'incomplete_ratings')

    def test_offline_verifier(self):
        # Exercise the actual scoring code and the archived comparison, without reading
        # any private files or writing fixtures into the release measurements.
        data = ROOT / 'docs/fidelity/123'
        engine = json.loads((data/'calibration.json').read_text())['artifacts']['engine']
        measured = mock.patch('verify122.digest', return_value=engine)   # the engine has moved on since
        measured.start()
        self.addCleanup(measured.stop)
        with TemporaryDirectory() as tmp:
            out = Path(tmp)
            (out/'legacy17').mkdir()
            for name in ('calibration.tsv','calibration.json'):
                for folder in (Path('.'), Path('legacy17')):
                    (out/folder/name).write_bytes((data/folder/name).read_bytes())
            calib = json.loads((out/'calibration.json').read_text())
            rows = []
            for style in index(data/'calibration.tsv'):
                row = dict(style=style, status='observed_target', base_votes=0,
                           base_examples=0, base_correct=0, base_rated=0, base_sources='', base_recognition='',
                           base_balanced_recognition='', base_score='')
                for group in ('candidate','reference'):
                    for key,value in dict(votes=100, rated=100, examples=2, correct=100, recognition=1,
                                          balanced_recognition=1, score=95, balanced_score=95).items():
                        row[group+'_'+key] = value
                    row[group+'_sources'] = json.dumps([[50,50,50]+[4750]*7]*2,separators=(',',':'))
                for field in FIELDS:
                    row[field] = row['balanced_'+field] = 95
                rows.append(row)

            def write():
                with (out/'listening.tsv').open('w',newline='') as f:
                    writer = csv.DictWriter(f, fieldnames=rows[0], delimiter='\t')
                    writer.writeheader()
                    writer.writerows(rows)
                state = dict(styles=150, weights=dict(zip(FIELDS, WEIGHTS)),
                             engine=calib['artifacts']['engine'], evidence=evidence(out, out),
                             previous_rules=True, status={'observed_target':150},
                             all_observed=True, candidate_votes=15000, reference_votes=15000,
                             candidate_rated=15000, reference_rated=15000)
                (out/'status.json').write_text(json.dumps(state))

            write()
            verify(out)
            legacy=out/'legacy17/calibration.json'
            original=legacy.read_bytes()
            legacy.write_bytes(original+b' ')
            with self.assertRaisesRegex(ValueError,'Changed measurement'):
                verify(out)
            legacy.write_text(json.dumps({**json.loads(original),'profile':'comparable16'}))
            write()
            with self.assertRaisesRegex(ValueError,'same recordings'):
                verify(out)
            legacy.write_bytes(original)
            rows[0]['reference_examples'] = 1
            write()
            with self.assertRaisesRegex(ValueError, 'Expected counts'):
                verify(out)
            rows[0]['reference_sources'] = json.dumps([[100,100,100]+[9500]*7])
            write()
            with self.assertRaisesRegex(ValueError, 'Inconsistent listening'):
                verify(out)
            rows.pop()
            write()
            with self.assertRaisesRegex(ValueError, 'Missing styles'):
                verify(out)
            (out/'listening.tsv').write_text('')
            with self.assertRaisesRegex(ValueError, 'Changed measurement'):
                verify(out)


if __name__ == '__main__':
    unittest.main()

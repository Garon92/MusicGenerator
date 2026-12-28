"""Detect altered arrangements, inconsistent measurements and stale results."""
import csv
import hashlib
from io import BytesIO
from pathlib import Path
import shutil
import tempfile
import unittest

import arrangement123 as proof
from release123 import OUT, additional, arrangement, index, repetition, verify


def stub(style, seed, payload):
    return f'{style}\t{seed}\t12\t22.5\t84\t9\t2\t{len(payload)}\n'.encode() + payload


class OfflineProof(unittest.TestCase):
    def setUp(self):
        old = b'\x11\x00\t\n'
        new = b'\x11\x00\t\r'
        self.reference = {(style, str(seed)): hashlib.sha256(old).hexdigest()
                          for style in ('a', 'b') for seed in range(2)}
        self.old = [stub(k, s, old) for k, s in self.reference]
        self.changed = stub('a', '0', new) + b''.join(self.old[1:])

    def test_one_seed_changes(self):
        report = proof.compare(BytesIO(self.changed), self.reference, {'a'})
        self.assertEqual([r['changed'] for r in report], [1, 0, 0, 0])
        self.assertEqual([r['target'] for r in report], [1, 1, 0, 0])

    def test_no_change_in_target(self):
        with self.assertRaisesRegex(ValueError, 'neither seed changed'):
            proof.compare(BytesIO(b''.join(self.old)), self.reference, {'a'})

    def test_one_bit_outside_target(self):
        with self.assertRaisesRegex(ValueError, 'changed outside targets'):
            proof.compare(BytesIO(self.changed[:-1] + b'\x0b'), self.reference, {'a'})

    def test_incomplete_or_duplicate(self):
        for data in (self.changed[:-1], self.changed + self.old[0],
                     self.changed[:-len(self.old[-1])], self.changed + stub('a', '2', b'X')):
            with self.subTest(data=data), self.assertRaises(ValueError):
                proof.compare(BytesIO(data), self.reference, {'a'})

    def test_unknown_target(self):
        with self.assertRaisesRegex(ValueError, 'unknown targets'):
            proof.baseline({'typo'})


class Published(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.out = Path(work.name)

    def mutate(self, filename, key, column, value):
        with (OUT/filename).open() as f:
            data = list(csv.DictReader(f, delimiter='\t'))
        row = next(r for r in data if r['style']==key)
        row[column] = value
        with (self.out/filename).open('w', newline='') as f:
            writer = csv.DictWriter(f, fieldnames=data[0], delimiter='\t')
            writer.writeheader()
            writer.writerows(data)

    def test_unrelated_style(self):
        self.mutate('arrangement.tsv','techno','current_sha256','0'*64)
        with self.assertRaisesRegex(ValueError, 'Unexpected change'):
            arrangement(self.out)

    def test_pair_average(self):
        self.mutate('check.tsv','rap','app','0')
        with self.assertRaisesRegex(ValueError, 'paired measurement'):
            additional(self.out, 'check', 27400, index(OUT/'calibration.tsv'))

    def test_reserved_samples(self):
        shutil.copyfile(OUT/'pairs.tsv', self.out/'check.tsv')
        with self.assertRaisesRegex(ValueError, 'reference group'):
            additional(self.out, 'check', 27400, index(OUT/'calibration.tsv'))

    def test_control(self):
        self.mutate('check.tsv','flamenco','delta_rhythm','-.1')
        with self.assertRaisesRegex(ValueError, 'Control audio differs'):
            additional(self.out, 'check', 27400, index(OUT/'calibration.tsv'))

    def test_unstable_improvement(self):
        for path in ('calibration.tsv','pairs.tsv','check.tsv','association'):
            if (OUT/path).is_dir():
                shutil.copytree(OUT/path,self.out/path)
            else:
                shutil.copyfile(OUT/path,self.out/path)
        self.mutate('repeat.tsv','dancehall','first','100')
        with self.assertRaisesRegex(ValueError, 'Unstable improvement'):
            repetition(self.out)

    def test_changed_evidence(self):
        shutil.copytree(OUT, self.out/'copy')
        with (self.out/'copy'/'paired.tsv').open('a') as f:
            f.write(' ')
        with self.assertRaisesRegex(ValueError, 'Stale engine'):
            verify(self.out/'copy')


if __name__ == '__main__':
    unittest.main()

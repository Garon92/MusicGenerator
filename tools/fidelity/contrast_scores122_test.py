"""Small synthetic checks for the offline section comparison."""
import hashlib
from pathlib import Path
import tempfile
import unittest

from contrast_scores122 import load


class ScoresTest(unittest.TestCase):
    def setUp(self):
        tree = tempfile.TemporaryDirectory()
        self.addCleanup(tree.cleanup)
        self.root = Path(tree.name)
        self.probe = self.root/'probe.tsv'
        self.header = 'style\tseed\tsection\tstart\tseconds\tbars\tclash\n'
        self.rows = ['s\t975731\ti\t0\t4\t2\t0\n', 's\t975731\ta\t4\t8\t4\t1\n',
                     's\t983650\ta\t0\t8\t4\t0\n']
        (self.root/'songs.tsv').write_text('style\tseed\tcore\tclean\ns\t975731\t1\t1\ns\t983650\t1\t1\n')
        (self.root/'rank.tsv').write_text('style\tproxy\tseparation\ns\t100\t1\n')

    def check_rows(self, rows):
        self.probe.write_text(self.header + ''.join(rows))
        return load(self.root, 0, 2, {'s'})['s']

    def test_digest_and_totals(self):
        row = self.check_rows(self.rows)
        self.assertEqual(row['sha256'], hashlib.sha256(''.join(self.rows).encode()).hexdigest())
        self.assertEqual((row['bars'], row['clash_bars'], row['sections']), (10, 1, 3))

    def test_bad_sections(self):
        for rows in [self.rows[:-1], self.rows + self.rows[:1], self.rows[1:],
                     [self.rows[0], self.rows[1].replace('\t4\t1', '\t4\t5'), self.rows[2]]]:
            with self.subTest(rows=rows), self.assertRaises(ValueError):
                self.check_rows(rows)

    def test_wrong_seed_series(self):
        self.check_rows(self.rows)
        with self.assertRaises(ValueError):
            load(self.root, 1, 2, {'s'})

    def test_stale_rank(self):
        (self.root/'rank.tsv').write_text('style\tproxy\tseparation\ns\t99\t1\n')
        with self.assertRaises(ValueError):
            self.check_rows(self.rows)


if __name__ == '__main__':
    unittest.main()

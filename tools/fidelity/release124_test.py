"""The 1.24 gate notices a changed engine, a changed table and a worse catalogue."""
import csv
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from release124 import FIELDS, index, TRAITS, verify


class Gate(unittest.TestCase):
    def setUp(self):
        work = TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.out = Path(work.name)
        self.rows = [dict(style=k, name=r['name'], group=r['family'], written=int(i < 90), before=20 + i % 70, after=1 + i % 12,
                          spectrum_before=3, spectrum_after=1.5, heard=k if i % 12 == 0 else 'techno' if k != 'techno' else 'house')
                     for i, (k, r) in enumerate(index(TRAITS).items())]
        self.write()
        verify(self.out, True, 'a')

    def write(self):
        with (self.out / 'genres.tsv').open('w', newline='', encoding='utf-8') as file:
            writer = csv.DictWriter(file, FIELDS, delimiter='\t', lineterminator='\n')
            writer.writeheader()
            writer.writerows(self.rows)

    def refuse(self, text, record=True, engine='a'):
        self.write()
        with self.assertRaisesRegex(ValueError, text):
            verify(self.out, record, engine)

    def test_accepts_its_own_record(self):
        self.assertEqual(verify(self.out, engine='a')['genres'], 150)

    def test_changed_engine(self):
        self.refuse('engine or the bank', False, 'b')

    def test_changed_table(self):
        self.rows[1]['after'] = 3
        self.refuse('table changed', False)

    def test_missing_genre(self):
        self.rows.pop()
        self.refuse('Incomplete')

    def test_wrong_place(self):
        self.rows[1]['after'] = 151
        self.refuse('Impossible place')

    def test_contradiction(self):
        self.rows[1]['heard'] = self.rows[1]['style']
        self.refuse('contradicts')

    def test_worse_catalogue(self):
        for r in self.rows:
            r['before'], r['after'] = r['after'], r['before']
            r['heard'] = r['style'] if r['after'] == 1 else r['heard'] if r['heard'] != r['style'] else 'techno' if r['style'] != 'techno' else 'house'
        self.refuse('lost ground')


if __name__ == '__main__':
    unittest.main()

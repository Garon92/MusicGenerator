"""Offline unit tests for historical identity exclusion and panel sampling."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from expand import (REGIONAL_DRILL, additional_profiles, audit, counts, identities,
                    leader, select, supplementary)
from expand_credits import BASE, Credit
from expand_tags import matching
from references_artists import FIELDS
from references_fetch import LABELS, save, table


def example(i):
    return dict(style='foo', split='test', artist=f'Name {i}', id=f'id{i}', pulse_track=f'piece{i}')


class Expansion(unittest.TestCase):
    def test_retires_both_historical_splits_and_aliases(self):
        rows = [example(i) for i in range(40)]
        rows[0]['split'] = 'train'
        used = set().union(*(identities(row) for row in rows))
        aliases = [{**example(76), 'artist': 'Name 0 And His Orchestra'},
                   {**example(77), 'id': 'id8'}, {**example(78), 'pulse_track': 'piece23'}]
        self.assertEqual(leader('Name 0/Guest vocalist'), leader('Name 0'))
        current = list(select(rows, {'foo': aliases + [example(i) for i in range(100)]}, used.copy()))
        self.assertEqual(len(current), 50)
        self.assertEqual([x['id'] for x in current if x['split'] == 'test'], [f'id{i}' for i in range(40, 60)])
        audit(current, used)
        for row in aliases:
            with self.assertRaises(ValueError):
                audit([row], used)

    def test_album_artist_and_collaboration_are_not_new(self):
        pilot = dict(artist='Artist A', artist_mbid='a/b', recording_mbid='rec', release_mbid='album')
        candidate = dict(style='k', split='test', artist='Other',
                         recording_mbid='rec2', release_mbid='album2', artist_mbid='c')
        for field, value in [('artist_mbid', 'c;b'), ('release_mbid', 'album'), ('recording_mbid', 'rec')]:
            with self.assertRaises(ValueError):
                audit([{**candidate, field: value}], identities(pilot))

    def test_no_new_samples_does_not_recycle_prior_test(self):
        rows = [example(i) for i in range(15)]
        used = set().union(*(identities(row) for row in rows))
        current = list(select(rows, {'foo': rows}, used.copy()))
        self.assertEqual(len(current), 15)
        self.assertTrue(all(x['split'] == 'train' for x in current))

    def test_rare_styles_first(self):
        current = list(select([], {'rare': [example(1)], 'many': [example(i) for i in range(25)]}, set()))
        self.assertEqual(len(current), 25)
        self.assertEqual(current[0]['style'], 'rare')
        audit(current, set())

    def test_track_filters_and_actual_tempo(self):
        base = {k: '0.5' for k in FIELDS}
        rows = [('id', 'artist', {'swing'}, track, dict(base, tempo=tempo, duration_ms=duration))
                for track, tempo, duration in [('x','90','120000'), ('x','101','150000'),
                                              ('y','180',''), ('z','99','12000'), ('q','0','120000')]]
        records = list(additional_profiles(rows, {'swing'}))
        self.assertEqual(len(records), 1)
        self.assertEqual(records[0]['tracks'], 2)
        self.assertIn(records[0]['tempo'], (90., 180.))

    def test_credits_must_identify_the_same_recording(self):
        parser = Credit()
        key, artist = 'a'*22, 'b'*22
        parser.feed(f'<meta property="og:url" content="{BASE}track/{key}">'
                    f'<meta name="music:musician" content="{BASE}artist/{artist}">'
                    '<meta name="music:musician_description" content="Name">')
        self.assertEqual(parser.single(key), (artist, 'Name'))
        self.assertIsNone(parser.single('c'*22))
        parser.feed(f'<meta name="music:musician" content="{BASE}artist/{key}">')
        self.assertIsNone(parser.single(key))

    def test_only_exact_recording_tags_and_unique_album_groups(self):
        tag = 'synthwave'
        r = {'id': 'first', 'tags': [{'name': tag, 'count': 1}], 'length': 95000,
             'releases': [{'status': 'Official', 'release-group': {'id': 'album'}}]}
        bad = [{**r, 'tags': [{'name': tag, 'count': 0}]}, {**r, 'length': 12000},
               {**r, 'tags': [{'name': 'synthwave pop', 'count': 1}]}, {**r, 'releases': []}]
        self.assertEqual(list(matching(bad, tag)), [])
        self.assertEqual(list(matching([r, {**r, 'id': 'second'}], tag)), [['first', 'album', 'musicbrainz']])

    def test_counts_keep_proxies_out_of_direct_support(self):
        mapping = {r['style']: r for r in table(LABELS)}
        examples = [dict(style=k, split='train') for k in ['piano', 'film', 'pop']]
        rows = {r['style']: r for r in counts(mapping, examples, examples)}
        self.assertEqual(len(rows), 150)
        self.assertEqual(rows['piano']['direct'], 0)
        self.assertEqual(rows['film']['direct'], 1)
        self.assertEqual(rows['pop']['direct'], 2)
        self.assertEqual(rows['techno']['total'], 0)

    def test_regional_drill_and_drill_and_bass_do_not_mix(self):
        with TemporaryDirectory() as d:
            p = Path(d)/'data.tsv'
            rows = [dict(track_id='t', track_artists='Name', genres=str([k]))
                    for k in ['drill and bass', 'uk drill']]
            save(p, rows[0], rows)
            self.assertEqual([tags for _, _, tags, _, _ in supplementary(p, {}) if tags], [{'uk drill'}])
            self.assertNotIn('drill and bass', REGIONAL_DRILL)


if __name__ == '__main__':
    unittest.main()

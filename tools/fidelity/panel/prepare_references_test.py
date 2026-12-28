"""Synthetic impulses and generated noise only. No library, renderer or network."""
from contextlib import redirect_stderr, redirect_stdout
import hashlib
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import numpy as np
import soundfile as sf

import prepare_references as p
import seal


def tsv(rows):
    return ('\n'.join('\t'.join(r) for r in [p.HEADER, *rows]) + '\n').encode()


class Preparation(unittest.TestCase):
    def setUp(self):
        cache = tempfile.TemporaryDirectory()
        self.addCleanup(cache.cleanup)
        self.root = Path(cache.name)
        self.out = self.root / 'prepared'
        self.src = self.root / 'local.tsv'
        self.a = ['pop','0','id-1','secret.flac','0.25','yes']
        self.b = ['pop','1','id-2','other.aiff','0','yes']
        for target, value in [('catalogue', lambda: {'pop'}), ('SECONDS', 1)]:
            fake = patch.object(p, target, value)
            fake.start()
            self.addCleanup(fake.stop)

    def test_all_150_slots(self):
        labels = {f's{i}' for i in range(150)}
        rows = [[k, str(j), f'anon-{k}-{j}', f'{k}-{j}.wav', '0', 'yes']
                for k in labels for j in (0, 1)]
        self.assertEqual(len(p.plan(tsv(rows), labels, False)), 300)
        with self.assertRaises(p.Invalid):
            p.plan(tsv(rows[:-1]), labels, False)

    def test_reject_manifest_before_opening_audio(self):
        for index, value in enumerate(('unknown','0','id-1','secret.flac','-1','no')):
            with self.subTest(field=index):
                bad = list(self.b)
                bad[index] = value
                self.src.write_bytes(tsv([self.a,bad]))
                with patch.object(p,'excerpt',side_effect=AssertionError), self.assertRaises(p.Invalid):
                    p.prepare(self.src, self.out)
                self.assertFalse(self.out.exists())
        for path in ('../etc', '/absolute', 'https://example.invalid/track', ''):
            with self.assertRaises(p.Invalid):
                p.plan(tsv([self.a[:3]+[path]+self.a[4:]]), {'pop'}, True)
        with self.assertRaises(p.Invalid):
            p.plan(tsv([self.b]), {'pop'}, True)

    def audio(self):
        data = np.zeros(44100*2)
        data[11025+4410] = .8
        sf.write(self.root/self.a[3], data, 44100)
        stereo = np.random.default_rng(42).standard_normal((48000,2)) * .05
        sf.write(self.root/self.b[3], stereo, 48000, subtype='PCM_24')
        self.src.write_bytes(tsv([self.b,self.a]))

    def test_dry_run_and_seal_picks_correct_round(self):
        self.audio()
        before = {f.name:f.read_bytes() for f in self.root.iterdir()}
        self.assertEqual(p.prepare(self.src), [1,1])
        self.assertEqual({f.name:f.read_bytes() for f in self.root.iterdir()}, before)
        self.assertEqual(p.prepare(self.src, self.out), [1,1])
        for name, old in before.items():
            self.assertEqual((self.root/name).read_bytes(), old)
        text = (self.out/'PREPARED.json').read_text()
        self.assertNotIn('secret', text)
        self.assertNotIn('id-1', text)
        record = json.loads(text)
        for i, artist in enumerate(('id-1','id-2')):
            path, info = seal.references_for(self.out, ['pop'], i)['pop']
            self.assertEqual(info['artist'], hashlib.sha256(artist.encode()).hexdigest())
            x, rate = sf.read(path, dtype='float32')
            self.assertEqual(rate, 48000)
            self.assertEqual(x.shape, (48000,2))
            self.assertEqual(record['clips'][i]['pcm_sha256'], hashlib.sha256(x.astype('<f4')).hexdigest())
            if i == 0:
                np.testing.assert_array_equal(x[:,0], x[:,1])
                self.assertEqual(np.argmax(x[:,0]), 4800)
            else:
                np.testing.assert_array_equal(x, sf.read(self.root/self.b[3],dtype='float32')[0])
        with self.assertRaises(p.Invalid):
            p.prepare(self.src, self.out)

    def test_cli_limited_disclosure(self):
        self.audio()
        self.a[-1] = 'no'
        self.src.write_bytes(tsv([self.a]))
        err = io.StringIO()
        with patch('sys.argv', ['prepare',str(self.src),'--pilot']), redirect_stderr(err):
            with self.assertRaises(SystemExit) as exit_code:
                p.main()
        self.assertEqual(exit_code.exception.code, 1)
        self.assertIn('oprávnění', err.getvalue())
        self.assertNotIn(str(self.root), err.getvalue())
        self.assertNotIn('secret', err.getvalue())
        self.assertNotIn('id-1', err.getvalue())
        self.a[-1] = 'yes'
        self.src.write_bytes(tsv([self.a]))
        out = io.StringIO()
        with patch('sys.argv', ['prepare',str(self.src),'--pilot']), redirect_stdout(out):
            p.main()
        self.assertIn('PILOT', out.getvalue())
        self.assertIn('bez zápisu', out.getvalue())
        self.assertFalse(self.out.exists())

    def test_lossy_content_rejected_despite_name(self):
        if 'OGG' not in sf.available_formats():
            self.skipTest('libsndfile without OGG')
        self.audio()
        sf.write(self.root/self.a[3], np.ones(64000)*.03, 48000, format='OGG',subtype='VORBIS')
        with self.assertRaisesRegex(p.Invalid, 'bezztrátový'):
            p.prepare(self.src, self.out)
        self.assertFalse(self.out.exists())

    def test_pilot_full_length_and_no_overwrite(self):
        self.src.write_bytes(tsv([self.a]))
        rng = np.random.default_rng(4)
        sf.write(self.root/self.a[3], .05*rng.standard_normal(8000*57), 8000)
        with patch.object(p, 'SECONDS', 56):
            with self.assertRaises(p.Invalid):
                p.prepare(self.src,self.out)
            p.prepare(self.src,self.out,pilot=True)
        self.assertTrue((self.out/'PILOT.json').exists())
        self.assertEqual(sf.info(self.out/'pop/0.wav').frames, 48000*56)
        self.assertFalse(seal.references_for(self.out,['pop'],1))
        empty = self.root/'empty'
        empty.mkdir()
        with self.assertRaises(p.Invalid):
            p.prepare(self.src, empty, pilot=True)
        self.assertEqual(list(empty.iterdir()), [])

    def test_duplicate_file_and_cross_format_copy(self):
        self.audio()
        original = self.root/self.a[3]
        other = self.root/self.b[3]
        other.write_bytes(original.read_bytes())
        with self.assertRaisesRegex(p.Invalid, 'stejný'):
            p.prepare(self.src, self.out)
        self.b[4] = self.a[4]
        self.src.write_bytes(tsv([self.a,self.b]))
        y, rate = sf.read(original)
        sf.write(other, y, rate, subtype='PCM_16')
        with self.assertRaisesRegex(p.Invalid, 'stejný'):
            p.prepare(self.src,self.out)
        self.assertFalse(self.out.exists())

    def test_reject_late_errors_without_leaving_partial_set(self):
        self.audio()
        other = self.root/self.b[3]
        for x in (np.ones(12000), np.zeros(48000), np.ones((48000,3)), np.full(48000,np.nan)):
            sf.write(other, x, 48000, subtype='FLOAT',format='WAV')
            with self.assertRaises(p.Invalid):
                p.prepare(self.src,self.out)
            self.assertFalse(self.out.exists())
        other.unlink()
        other.symlink_to(self.root/self.a[3])
        with self.assertRaises(p.Invalid):
            p.prepare(self.src,self.out)
        self.assertFalse(self.out.exists())


if __name__ == '__main__':
    unittest.main()

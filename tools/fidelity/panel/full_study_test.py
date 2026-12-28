"""Private study orchestration with temporary synthetic data and mocked audio."""
from contextlib import ExitStack, redirect_stdout
import io
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import full_study as study
import clips
import numpy as np


class FullStudy(unittest.TestCase):
    def setUp(self):
        stack=ExitStack()
        self.addCleanup(stack.close)
        self.root=Path(stack.enter_context(tempfile.TemporaryDirectory()))
        self.styles=study.labels()
        self.assertEqual(len(self.styles),150)
        self.refs=self.root/'ref'
        self.style=self.styles[0]
        self.group=self.refs/self.style
        self.group.mkdir(parents=True)
        for i in study.ROUNDS:
            (self.group/f'{i}.wav').write_bytes(bytes([i]))
            (self.group/f'{i}.artist').write_text(str(i))
        self.info=SimpleNamespace(channels=2,frames=study.LENGTH,samplerate=study.RATE)
        stack.enter_context(patch.object(study.sf,'info',return_value=self.info))

    def test_require_complete_collection(self):
        with self.assertRaisesRegex(ValueError,'149 styles'):
            study.sources(self.refs,self.styles)
        (self.group/'1.wav').unlink()
        with self.assertRaisesRegex(ValueError,'Round 1'):
            study.sources(self.refs,[self.style])

    def test_duplicate_sources(self):
        (self.group/'1.wav').write_bytes(bytes([0]))
        with self.assertRaisesRegex(ValueError,'Repeated control'):
            study.sources(self.refs,[self.style])

    def test_explicit_pilot(self):
        (self.refs/'PILOT.json').write_text('{}')
        with self.assertRaisesRegex(ValueError,'Pilot'):
            study.sources(self.refs,[self.style])

    def test_artist_and_length(self):
        for key,bad in [('channels',1),('frames',study.LENGTH-1),('samplerate',44100)]:
            with patch.object(self.info,key,bad),self.assertRaisesRegex(ValueError,'stereo'):
                study.sources(self.refs,[self.style])
        (self.group/'1.artist').write_text('0')
        with self.assertRaisesRegex(ValueError,'artist'):
            study.sources(self.refs,[self.style])

    def test_all_groups_two_rounds(self):
        expected=study.sources(self.refs,[self.style])
        items=[]
        for i in study.ROUNDS:
            for g in ('candidate','base','reference'):
                meta=expected[i,self.style] if g=='reference' else {'seed':study.round_seed(self.style,i)}
                items.append(dict(style=self.style,group=g,sha256=f'{i}-{g}',**meta))
        study.confirm(items,[self.style],expected)
        for change in (dict(artist='bad'),dict(sha256=items[2]['sha256']),dict(source='changed')):
            with self.assertRaises(ValueError):
                study.confirm(items[:-1]+[dict(items[-1],**change)],[self.style],expected)
        with self.assertRaises(ValueError):
            study.confirm(items[:-1],[self.style],expected)
        with self.assertRaisesRegex(ValueError,'starting points'):
            study.confirm([dict(items[0],seed=-1)]+items[1:],[self.style],expected)

    def test_abort_leaves_no_partial_questionnaire(self):
        args=SimpleNamespace(out=self.root/'study',cache=self.root/'cache',base='one',
                             candidate='two',jobs=1,check_only=False,references=self.refs)
        args.base,args.candidate=map(Path,(args.base,args.candidate))
        with patch.object(study,'labels',return_value=[self.style]), \
              patch.object(study,'build',side_effect=['a','b']), \
              patch.object(study,'generate',side_effect=[None,ValueError('interrupted')]), \
              patch.object(study,'registry',return_value=dict(builds=dict(base='a',candidate='b'))):
            with self.assertRaisesRegex(ValueError,'interrupted'):
                study.run(args)
            self.assertFalse(args.out.exists())

    def test_seal_both_rounds_with_entire_catalogue(self):
        # Exercise the actual study builder, authoring, registry and importer.
        # Stand in for only the two audio sources, codec and audio file headers.
        for style in self.styles[1:]:
            folder=self.refs/style
            folder.mkdir()
            for i in study.ROUNDS:
                (folder/f'{i}.wav').write_bytes(f'{style}-{i}'.encode())
                (folder/f'{i}.artist').write_text(f'artist-{style}-{i}')
        args=SimpleNamespace(out=self.root/'study',cache=self.root/'cache',base=self.root/'base',
                             candidate=self.root/'new',jobs=1,check_only=False,references=self.refs)
        for folder in (args.base,args.candidate):
            (folder/study.BANK).mkdir(parents=True)
            (folder/study.BANK/'key.mgi').write_bytes(b'synthetic')
            (folder/'mgen').write_bytes(folder.name.encode())
        def encoded(items, folder):
            for _,r in items:
                path=folder/r['file']
                path.write_bytes(r['id'].encode())
                r.update(lufs=-19.,peak=.6,bytes=path.stat().st_size,sha256=clips.sha(path))
            return [r for _,r in items]
        def excerpt(p,b,s,seed):
            return np.zeros((20,2)),dict(seed=seed)
        with patch.object(clips,'LENGTH',20), patch.object(clips,'excerpt',side_effect=excerpt), \
                patch.object(clips.sf,'read',return_value=(np.zeros((20,2)),study.RATE)), \
                patch.object(clips,'encode',side_effect=encoded), redirect_stdout(io.StringIO()):
            study.run(args)
        for i in study.ROUNDS:
            folder=args.out/f'round-{i}'
            private=json.loads((folder/'private.json').read_text())
            self.assertEqual(private['round'],i)
            self.assertEqual(len(private['clips']),450)
            self.assertTrue((folder/'index.html').is_file())
        with self.assertRaises(FileExistsError):
            study.run(args)


if __name__=='__main__':
    unittest.main()

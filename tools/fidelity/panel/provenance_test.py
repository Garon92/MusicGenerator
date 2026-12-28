"""Private provenance checks on synthetic bytes. No renderer, recordings or votes."""
from contextlib import ExitStack, redirect_stdout
import io
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import numpy as np

import clips
import seal
from write_page import check_name


class Provenance(unittest.TestCase):
    def setUp(self):
        stack=ExitStack()
        self.addCleanup(stack.close)
        self.root=Path(stack.enter_context(TemporaryDirectory()))
        self.base=self.root/'base'
        self.candidate=self.root/'candidate'
        self.out=self.root/'out'
        bank=Path('app/src/main/assets/bank')
        for folder in (self.base,self.candidate):
            (folder/bank).mkdir(parents=True)
            (folder/bank/'key.mgi').write_bytes(b'synthetic bank')
            (folder/'mgen').write_bytes(folder.name.encode())
        self.args=SimpleNamespace(base=self.base/'mgen',bank=self.base/bank,
            candidate=self.candidate/'mgen',candidate_bank=self.candidate/bank,
            out=self.out,cache=self.root/'cache',references=None,round=0,jobs=1)
        traits=self.root/'traits.tsv'
        traits.write_text('style\nfixture\n')
        stack.enter_context(patch.object(clips,'TRAITS',traits))
        # The catalogue and paired seed checks run separately in evaluate_test.
        stack.enter_context(patch.object(seal,'check_round',return_value={'fixture'}))
        stack.enter_context(patch.object(seal,'write_page',
            side_effect=lambda src,dst: dst.write_bytes(b'fixture questionnaire')))
        stack.enter_context(patch.object(clips,'LENGTH',12000))
        self.extract=stack.enter_context(patch.object(clips,'excerpt',side_effect=lambda p,b,s,seed:
            (np.full((12000,2),.1),dict(seed=seed))))
        meter=stack.enter_context(patch.object(clips.pyln,'Meter'))
        meter.return_value.integrated_loudness.return_value=-18.
        stack.enter_context(patch.object(clips.sf,'write',side_effect=lambda path,*a,**kw:
            path.write_bytes(b'fixture '+path.stem.encode())))
        stack.enter_context(patch.object(clips.sf,'read',side_effect=lambda *a,**kw:
            (np.full((12000,2),.1),clips.RATE)))
        stack.enter_context(redirect_stdout(io.StringIO()))

    def reference(self):
        self.args.references=self.root/'references'
        folder=self.args.references/'fixture'
        folder.mkdir(parents=True)
        wav=folder/'private-b.wav'
        wav.write_bytes(b'fake WAV')
        wav.with_suffix('.artist').write_text('private artist')
        return wav

    def register(self,stage=None):
        return seal.registry(self.out,self.base,self.candidate,stage,self.args.references)

    def test_round_trip_and_detached_registry(self):
        # Pre-warm exactly one base excerpt, then reuse it with a candidate.
        candidate=self.args.candidate
        self.args.candidate=None
        clips.generate(self.args)
        self.args.candidate=candidate
        clips.generate(self.args)
        self.assertEqual(self.extract.call_count,2)
        public=self.root/'staged'
        study=self.register(public)
        self.assertEqual({p.name for p in public.iterdir()},{'index.html','zvuk'})
        self.assertEqual(study['builds']['base'],seal.build(self.base))
        self.assertEqual(study['builds']['candidate'],seal.build(self.candidate))
        seal.check_registry(self.out,study)
        seal.check_registry(public,study)
        seal.check_registry(self.root,study)
        # Replacing a build in an otherwise detached manifest is detectable.
        study['builds']['candidate']=['f'*64,'e'*64]
        with self.assertRaisesRegex(ValueError,'differs from render'):
            seal.check_registry(self.root,study)

    def test_build_changed_during_render(self):
        def changed(*args):
            self.args.base.write_bytes(b'different generator')
            return np.full((12000,2),.1),dict(seed=args[-1])
        self.extract.side_effect=changed
        with self.assertRaisesRegex(ValueError,'changed during render'):
            clips.generate(self.args)
        self.assertFalse(any(self.args.cache.rglob('*.npz')))
        self.assertFalse((self.out/'render.json').exists())

    def test_build_bank_manifest_and_output_swap(self):
        clips.generate(self.args)
        for path in (self.args.base,self.args.candidate,self.args.bank/'key.mgi',
                     self.args.candidate_bank/'key.mgi',next((self.out/'zvuk').iterdir())):
            with self.subTest(path=path):
                data=path.read_bytes()
                path.write_bytes(b'!'*len(data))
                with self.assertRaisesRegex(ValueError,'differs from render'):
                    self.register()
                path.write_bytes(data)
        # Swap the actual clips.json with a manifest from another build.
        self.args.candidate.write_bytes(b'other generator')
        self.args.out=self.root/'other'
        clips.generate(self.args)
        self.args.candidate.write_bytes(b'candidate')
        (self.out/'clips.json').write_bytes((self.args.out/'clips.json').read_bytes())
        with self.assertRaisesRegex(ValueError,'manifest differs'):
            self.register()
        self.assertFalse((self.out/'private.json').exists())

    def test_wav_order_and_artist_are_bound_at_render(self):
        wav=self.reference()
        clips.generate(self.args)
        # Even identical WAVs with the same artist cannot disguise a newly
        # inserted entry or an append after the selected round.
        for name in ('private-a.wav','private-c.wav'):
            new=wav.with_name(name)
            new.write_bytes(wav.read_bytes())
            new.with_suffix('.artist').write_text('private artist')
            with self.assertRaisesRegex(ValueError,'WAV order'):
                self.register()
            new.unlink()
        for changed in (wav,wav.with_suffix('.artist')):
            data=changed.read_bytes()
            changed.write_bytes(b'other')
            with self.assertRaisesRegex(ValueError,'Reference selection'):
                self.register()
            changed.write_bytes(data)
        with self.assertRaisesRegex(ValueError,'Never publish'):
            self.register(self.root/'public')
        study=self.register()
        self.assertNotIn('private-',json.dumps(study))
        self.assertNotIn('private artist',json.dumps(study))

    def test_wav_changed_during_render(self):
        wav=self.reference()
        original=clips.encode
        def change(*args):
            result=original(*args)
            wav.write_bytes(b'other source')
            return result
        with patch.object(clips,'encode',side_effect=change):
            with self.assertRaisesRegex(ValueError,'changed during render'):
                clips.generate(self.args)
        self.assertFalse((self.out/'render.json').exists())

    def test_change_during_seal(self):
        clips.generate(self.args)
        def change(src,dst):
            dst.write_text('fixture')
            self.args.candidate.write_bytes(b'other generator')
        with patch.object(seal,'write_page',side_effect=change):
            with self.assertRaisesRegex(ValueError,'differs from render'):
                self.register()
        self.assertFalse((self.out/'private.json').exists())

    def test_local_files_verified_and_metadata_required(self):
        clips.generate(self.args)
        study=self.register()
        for name in ('index.html',study['clips'][0]['file'],'clips.json','render.json'):
            path=self.out/name
            data=path.read_bytes()
            path.write_bytes(b'!'*len(data))
            with self.assertRaises(ValueError):
                seal.check_registry(self.out,study)
            path.write_bytes(data)
        for key,bad in [('sha256',None),('bytes',True),('bytes',0),('bytes',1.)]:
            records=[dict(c) for c in study['clips']]
            records[0][key]=bad
            detached=dict(study,clips=records,render=seal.render_record(study['builds'],records,0))
            with self.assertRaisesRegex(ValueError,'digest or size'):
                seal.check_registry(self.root,detached)

    def test_only_opaque_matching_filenames(self):
        for key,name in [('A'*24,'A'*24), ('f'*24,'base_punk'), ('0'*24,'1'*24), ('1','1')]:
            with self.assertRaises(ValueError):
                check_name(dict(id=key,file=f'zvuk/{name}.mp3'))


if __name__=='__main__':
    unittest.main()

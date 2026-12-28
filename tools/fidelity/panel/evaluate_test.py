"""Artificial ballots exercise the offline importer only. Never used in a study."""
import csv
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from evaluate import evaluate, load_studies, read_answers, summarize, verdict, weighted, wilson
from write_page import HERE, questions, study_key
from seal import build, render_record, fingerprints, reference_info, registry, round_seed


class Panel(unittest.TestCase):
    def setUp(self):
        with (HERE.parent/'traits.tsv').open() as f:
            self.labels=list(csv.DictReader(f,delimiter='\t'))
        self.pools=[line.split() for line in (HERE/'groups.txt').read_text().splitlines()]
        self.clips=[dict(style=r['style'],id=f'{i:024x}',seed=47,group='candidate',file=f'zvuk/{i:024x}.mp3')
                    for i,r in enumerate(self.labels)]
        study=study_key(self.clips,self.labels)
        for clip in self.clips:
            clip['study']=study
        self.first=self.pools[0][0]
        self.votes=[dict(listener='a'*32,study=study,position=i,id=next(c['id'] for c in self.clips if c['style']==g[0]),
                         options=g[:4],guess=g[0],ratings=[95]*7) for i,g in enumerate(self.pools[:10],1)]

    def test_equal_odds_without_sound(self):
        from collections import Counter, defaultdict
        from itertools import permutations
        survey=questions(self.clips,self.labels)
        self.assertEqual(len(survey['items']),150)
        for pool in self.pools:
            counts=defaultdict(Counter)
            for draw in permutations(pool,4):
                counts[tuple(sorted(draw))][draw[0]]+=1
            for quartet,c in counts.items():
                self.assertEqual(set(c),set(quartet))
                self.assertEqual(max(c.values())/sum(c.values()),.25)
        with self.assertRaisesRegex(ValueError,'Incomplete'):
            questions(self.clips[1:],self.labels)
        for bad in [None,[],self.pools[1][:4],[self.first]*4,self.pools[0][1:5]]:
            with self.assertRaisesRegex(ValueError,'Invalid'):
                evaluate(self.clips,self.labels,[dict(self.votes[0],options=bad)])

    def test_scales(self):
        self.assertEqual(weighted([100]*7),100)
        self.assertEqual(weighted([100,100,0,0,0,0,0]),40)
        self.assertEqual(weighted([0,0,100,100,0,0,0]),30)
        for bad in ([100]*6,[0]*6+[101],[0]*6+[float('nan')]):
            with self.assertRaises(ValueError):
                weighted(bad)
        self.assertIsNone(wilson(0,0))
        self.assertLess(wilson(1,1)[0],.95)
        self.assertIsNone(summarize([]))

    def test_dedup_and_blind(self):
        results=evaluate(self.clips,self.labels,self.votes+self.votes,True)
        self.assertEqual(len([s for s in results.values() if s['candidate']]),8)
        row=results[self.first]
        self.assertEqual(row['candidate']['n'],1)
        self.assertEqual(row['status'],'no_blind_reference')
        self.assertIsNone(row['reference'])
        # Same seed with distinct opaque MP3 IDs remains one example.
        alias=dict(self.clips[0],id='d'*24,file='zvuk/'+'d'*24+'.mp3')
        extra=dict(self.votes[0],listener='b'*32,id=alias['id'],guess='?')
        item=evaluate(self.clips+[alias],self.labels,[*self.votes,extra])[self.first]['candidate']
        self.assertEqual((item['clips'],item['recognition']),(1,.5))
        self.assertEqual(evaluate(self.clips,self.labels,[])[self.first]['status'],'no_votes')
        for q in questions(self.clips,self.labels)['items']:
            self.assertIn(q['style'],q['pool'])

    def test_partial_exports(self):
        full=self.votes[:8]
        pending=[dict(row,ratings=None) for row in full]
        partial=[full[0],*pending[1:]]
        with TemporaryDirectory() as d:
            paths=[]
            for i,rows in enumerate([pending[:1],pending,partial,full]):
                path=Path(d)/str(i)
                path.write_text(json.dumps(rows))
                paths.append(path)
            run=lambda files:evaluate(self.clips,self.labels,read_answers(files))
            one=run(paths[:1])[self.first]
            self.assertEqual(one['status'],'incomplete_ratings')
            self.assertEqual(one['candidate']['rated'],0)
            self.assertEqual(one['candidate']['n'],1)
            self.assertEqual(one['candidate']['correct'],1)
            self.assertIsNone(one['candidate']['score'])
            self.assertEqual(one['candidate']['ratings'],{})
            some=run(paths[:3])
            self.assertEqual(sum(r['status']=='incomplete_ratings' for r in some.values()),7)
            self.assertEqual(some[self.first]['candidate']['rated'],1)
            self.assertEqual(run(paths),run(paths[::-1]))
            self.assertEqual(run(paths),run(paths[-1:]))
            for invalid in [[],full[:1],pending[1:],pending[::-1],pending+self.votes[8:],
                            [pending[0],*full[1:]], [dict(full[0],listener='b'*32),*full[1:]]]:
                paths[0].write_text(json.dumps(invalid))
                with self.assertRaises(ValueError):
                    run([paths[0]])

    def test_unrated_sources(self):
        mixed=summarize([('b',True,None),('b',False,None),('a',True,[92]*7)])
        self.assertEqual(mixed['recognition'],2/3)
        self.assertEqual(mixed['balanced_recognition'],.75)
        self.assertEqual((mixed['n'],mixed['rated'],mixed['clips']),(3,1,2))
        self.assertEqual((mixed['score'],mixed['balanced_score']),(92,92))
        self.assertEqual(mixed['sources'],[[1,1,1]+[92]*7,[2,1,0]+[0]*7])
        # Every group must be completely rated before accepting a style.
        top=summarize([(i//50,True,[100]*7) for i in range(100)])
        almost=summarize([(i//50,True,[100]*7 if i else None) for i in range(100)])
        for args in [(almost,top),(top,almost),(top,top,almost)]:
            self.assertEqual(verdict(*args),'incomplete_ratings')

    def test_positions(self):
        first=evaluate(self.clips,self.labels,self.votes,True)
        self.assertEqual(evaluate(self.clips,self.labels,self.votes[::-1],True),first)
        with self.assertRaises(ValueError):
            evaluate(self.clips,self.labels,[self.votes[0],dict(self.votes[1],position=1)])
        old=dict(self.votes[0])
        del old['ratings']
        with self.assertRaises(ValueError):
            evaluate(self.clips,self.labels,[old])

    def test_reject(self):
        for changed in (dict(id='ghost'),dict(guess='unknown'),dict(listener='x'),
                        dict(ratings=[True]*7),dict(ratings=[101]*7),dict(guess='?'),
                        dict(ratings=[95]*6+[None]),dict(ratings=[94]*7),
                        dict(options=self.votes[0]['options'][::-1]),dict(study='0'*20),
                        dict(position=True),dict(position=11)):
            with self.assertRaises(ValueError):
                evaluate(self.clips,self.labels,[*self.votes,dict(self.votes[0],**changed)])
        with TemporaryDirectory() as d:
            root=Path(d)
            (root/'clips.json').write_text(json.dumps([dict(self.clips[0],group='reference')]))
            with self.assertRaisesRegex(ValueError,'Never publish'):
                registry(root,None,None,root/'out')
            docs=[root/'a',root/'b']
            for i,path in enumerate(docs):
                path.write_text(json.dumps({'builds':{'candidate':i}}))
            with self.assertRaisesRegex(ValueError,'Different'):
                load_studies(docs)

    def study(self,number,candidate=None,reference=None):
        clips=[dict(style=r['style'],seed=round_seed(r['style'],number),group=g)
               for r in self.labels for g in ('candidate','base')]
        if reference is not None:
            clips.append(dict(style=self.first,group='reference',**reference))
        for i,clip in enumerate(clips,1+number*1000):
            clip.update(id=f'{i:024x}',file=f'zvuk/{i:024x}.mp3',sha256=f'{i:064x}',bytes=1)
        meta=dict(base=['0'*64,'1'*64],candidate=candidate or ['2'*64,'3'*64],**fingerprints())
        return dict(builds=meta,clips=clips,round=number,html='d'*64,
                    render=render_record(meta,clips,number))

    def test_build_evidence(self):
        with TemporaryDirectory() as d:
            root=Path(d)
            bank=root/'app/src/main/assets/bank'
            bank.mkdir(parents=True)
            (bank/'key.mgi').write_bytes(b'instrument')
            (root/'mgen').write_bytes(b'current')
            path=root/'private.json'
            study=self.study(0,candidate=build(root))
            # Never infer a historical pilot's round or fabricate evidence.
            for field in ('round','html','render'):
                path.write_text(json.dumps({k:v for k,v in study.items() if k!=field}))
                with self.assertRaises(ValueError):
                    load_studies([path],candidate=root)
            path.write_text(json.dumps(study))
            self.assertEqual(len(load_studies([path],candidate=root)),300)
            for file in (root/'mgen',bank/'key.mgi'):
                data=file.read_bytes()
                file.write_bytes(b'changed')
                with self.assertRaisesRegex(ValueError,'Different candidate'):
                    load_studies([path],candidate=root)
                file.write_bytes(data)
            for key in study['builds']:
                for bad in (None,'f'*64,['invalid','f'*64]):
                    with self.subTest(key=key,bad=bad):
                        meta=dict(study['builds'])
                        if bad is None:
                            del meta[key]
                        else:
                            meta[key]=bad
                        path.write_text(json.dumps(dict(study,builds=meta)))
                        with self.assertRaises(ValueError):
                            load_studies([path])
            meta=dict(study['builds'],candidate=study['builds']['base'])
            path.write_text(json.dumps(dict(study,builds=meta)))
            with self.assertRaisesRegex(ValueError,'Matched builds'):
                load_studies([path])

    def test_round_and_reference_identity(self):
        with TemporaryDirectory() as d:
            root=Path(d)
            folder=root/self.first
            folder.mkdir()
            docs=[root/'pilot1.json',root/'pilot2.json']
            for i,path in enumerate(docs):
                (folder/f'{i}.wav').write_bytes(b'same private source')
                (folder/f'{i}.artist').write_text(f'artist {i}')
                study=self.study(i,reference=reference_info(root,self.first,i))
                path.write_text(json.dumps(study))
                self.assertEqual(len(load_studies([path])),301)
            with self.assertRaisesRegex(ValueError,'Conflicting artists'):
                load_studies(docs)
            with self.assertRaisesRegex(ValueError,'requested round'):
                reference_info(root,self.first,-1)
            (root/'clips.json').write_text(json.dumps(study['clips']))
            with self.assertRaisesRegex(ValueError,'seed does not match'):
                registry(root,None,None,references=root,number=0)
            for bad in (-1,True,0,1.0,None):
                path.write_text(json.dumps(dict(study,round=bad)))
                with self.assertRaisesRegex(ValueError,'round'):
                    load_studies([path])
            del study['round']
            path.write_text(json.dumps(study))
            with self.assertRaisesRegex(ValueError,'round'):
                load_studies([path])
            for key in ('artist','source'):
                study['clips'][-1][key]=''
                study['render']=render_record(study['builds'],study['clips'],1)
                (root/'clips.json').write_text(json.dumps(study['clips']))
                path.write_text(json.dumps(dict(study,round=1)))
                with self.assertRaisesRegex(ValueError,'source or artist'):
                    load_studies([path])
                study['clips'][-1].update(reference_info(root,self.first,1))

    def test_criteria(self):
        sample=lambda n,marks=[95]*7,correct=100:summarize([(i,i<correct,marks) for i in range(n)])
        top=sample(100)
        self.assertEqual(verdict(None,None),'no_votes')
        self.assertEqual(verdict(sample(100,[84]+[100]*6),top),'below_target')
        self.assertEqual(verdict(sample(100,[94]*7),top),'below_target')
        self.assertEqual(verdict(sample(100,correct=94),top),'below_recognition')
        self.assertEqual(verdict(top,sample(100,correct=94)),'check_reference_labels')
        self.assertEqual(verdict(top,sample(2)),'uncertain_recognition')
        self.assertEqual(verdict(sample(1),top),'single_example')
        self.assertEqual(verdict(top,top),'observed_target')


if __name__=='__main__':
    unittest.main()

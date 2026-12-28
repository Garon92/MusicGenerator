"""Reconcile the raw three batches against 1.22 and the 1.21 checkpoint."""
import argparse
import json
from pathlib import Path

from contrast_scores122 import load, save
from inputs import fileset
from report import ROOT, TRAITS, digest, index, read

OLD = ROOT / 'docs/fidelity/122-release'


def compare(root, out):
    styles = set(index(TRAITS))
    archive = {(r['start'], r['style']): r for r in read(OLD/'scores.tsv')}
    records = []
    for first, count, folder in [(0, 100, '{}'), (410, 40, '{}-fresh'), (2000, 100, 'study-{}')]:
        prev, current = [load(root/folder.format(label), first, count, styles)
                         for label in ('base', 'app')]
        for k in sorted(styles):
            saved = archive[str(first), k]
            x, y = prev[k], current[k]
            if x['proxy'] != saved['app']:
                raise ValueError(f'Baseline differs from 1.22: {first} {k}')
            records.append(dict(start=first, songs_per_style=count, style=k, base=saved['base'],
                                previous=x['proxy'], app=y['proxy'], previous_music=x['musical45'],
                                app_music=y['musical45'], previous_sha256=x['sha256'], app_sha256=y['sha256']))
    save(out/'scores.tsv', records)

    # Reconstruct the path names in the previous release manifest, even
    # when the 1.22 folder has been moved from app to base.
    def artifacts(p):
        return json.loads((p/'calibration.json').read_text())['artifacts']
    old, new = artifacts(OLD), artifacts(out)
    if new['engine'] != digest():
        raise ValueError('Wrong engine for calibration')
    sources = dict(engine=digest(), base_inputs=old['old'], new_inputs=new['new'])
    for name, manifest in [('base', old), ('app', new)]:
        path = root/name
        render = fileset(path, [path/'mgen',path/'probe',*(path/'app/src/main/assets/bank').glob('*.mgi')])
        if render != manifest['new_renderer']:
            raise ValueError('Different renderer, probe or bank for '+name)
        sources[name+'_renderer'] = render
        for batch, folder in [('pairs','independent-'+name), ('check',name+'-27400')]:
            path = root/folder
            sources[batch+'_'+name] = fileset(path, [path/'probe.tsv',*(path/'audio').glob('*.json')])
    for r in read(out/'arrangement.tsv'):
        if r['changed']=='0':
            path = 'audio/{}-{}.json'.format(r['style'],r['seed'])
            if (root/'base-fresh'/path).read_bytes() != (root/'app-fresh'/path).read_bytes():
                raise ValueError('Descriptor changed for identical arrangement '+path)
    (out/'score-inputs.json').write_text(json.dumps(sources, indent=2)+'\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', required=True, type=Path)
    parser.add_argument('--out', required=True, type=Path)
    compare(**vars(parser.parse_args()))

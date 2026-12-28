"""Tie the front-end report to the exact acoustic inputs of a comparison."""
import hashlib


def fileset(root, paths):
    digest = hashlib.sha256()
    for path in sorted(paths):
        digest.update(path.relative_to(root).as_posix().encode() + b'\0')
        digest.update(hashlib.sha256(path.read_bytes()).digest())
    return digest.hexdigest()


def inputs(base, after, ref):
    def production(folder):
        return fileset(folder, [folder / 'probe.tsv', *(folder / 'audio').glob('*.json')])
    return dict(base=production(base), candidate=production(after),
                reference=fileset(ref, [ref / 'artists.tsv', ref / 'acoustic.tsv']))

"""Measure the live engine in matched, counterbalanced pairs. See docs/fidelity/cost.md."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import hashlib
import json
import math
from pathlib import Path
import platform
import random
import statistics
import subprocess

HERE = Path(__file__).resolve().parent
METRICS = ['render_ms_per_s', 'setup_cpu_ms', 'bank_mib', 'peak_rss_mib']


def signature(inputs):
    engine, library, bank = inputs
    files = [library, *sorted((engine / 'src').glob('*.h')), *sorted(bank.glob('*.mgi'))]
    digest = hashlib.sha256()
    for path in files:
        digest.update(path.name.encode())
        digest.update(hashlib.sha256(path.read_bytes()).digest())
    return digest.hexdigest()


def build(probe, inputs):
    engine, library, _ = inputs
    subprocess.run(['c++', '-std=c++20', '-O3', '-DNDEBUG', '-pthread', '-I', engine / 'src',
                    HERE / 'cost.cpp', library, '-o', probe], check=True)


def report(rows, styles):
    summary = {}
    for key in METRICS:
        old = [row['old_' + key] for row in rows]
        new = [row['new_' + key] for row in rows]
        summary[key] = {}
        for label, values in [('old', old), ('new', new)]:
            summary[key][label] = dict(mean=statistics.mean(values), median=statistics.median(values),
                                       p95=sorted(values)[math.ceil(.95 * len(values)) - 1], maximum=max(values))
        summary[key]['difference_pct'] = 100 * (sum(new) / sum(old) - 1) if sum(old) else None
    # Resample whole styles. Keep both versions and all seeds for a style together.
    key = METRICS[0]
    groups = {}
    for row in rows:
        a, b = groups.setdefault(row['style'], [0., 0.])
        groups[row['style']] = [a + row['old_' + key], b + row['new_' + key]]
    rng = random.Random(1992)
    changes = []
    for _ in range(5000):
        before, after = zip(*(groups[style] for style in rng.choices(styles, k=len(styles))))
        changes.append(100 * (sum(after) / sum(before) - 1))
    changes.sort()
    summary[key]['style_resampling_95_pct'] = [changes[124], changes[4874]]
    return summary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out', type=Path)
    for version in ('old', 'new'):
        parser.add_argument('--' + version, required=True, type=Path, nargs=3, metavar=('ENGINE', 'LIBENGINE_A', 'BANK'))
    parser.add_argument('--styles', nargs='+')
    parser.add_argument('--seeds', type=int, nargs='+', default=[41865, 78795])
    parser.add_argument('--seconds', type=int, default=24)
    parser.add_argument('--warmup', type=int, default=8)
    parser.add_argument('--jobs', type=int, default=3)
    args = parser.parse_args()
    with (HERE / 'traits.tsv').open(encoding='utf-8') as stream:
        catalogue = [row['style'] for row in csv.DictReader(stream, delimiter='\t')]
    styles = args.styles or catalogue
    if len(catalogue) != 150 or len(set(catalogue)) != 150 or not set(styles) <= set(catalogue):
        parser.error('expected the 150 style catalogue and known style IDs')
    if len(set(styles)) != len(styles) or len(set(args.seeds)) != len(args.seeds):
        parser.error('duplicate style or seed')
    if not all(0 <= seed < 2**64 for seed in args.seeds):
        parser.error('expected 64-bit unsigned seed')
    if min(args.seconds, args.warmup, args.jobs) < 1:
        parser.error('expected positive seconds, warmup and job count')
    args.out.mkdir(exist_ok=True, parents=True)
    inputs = {'old': args.old, 'new': args.new}
    probes = {v: (args.out / ('cost-' + v)).resolve() for v in inputs}
    signatures = {v: signature(inp) for v, inp in inputs.items()}
    for version, parts in inputs.items():
        build(probes[version], parts)

    def paired(case):
        style, seed, first = case
        record = dict(style=style, seed=seed, first=first)
        for version in ([first, 'new'] if first == 'old' else [first, 'old']):
            command = [probes[version], inputs[version][2], style, str(seed), str(args.warmup), str(args.seconds)]
            values = subprocess.check_output(command, text=True).strip().split('\t')
            cpu, setup, bank, rss = map(float, values)
            if not all(math.isfinite(x) and x >= 0 for x in (cpu, setup, bank, rss)):
                raise ValueError(f'Bad measurements for {style}, {seed}, {version}')
            metrics = [1000 * cpu / args.seconds, 1000 * setup, bank / 2**20, rss / 2**20]
            record.update({version + '_' + k: v for k, v in zip(METRICS, metrics)})
        return record

    # Interleave old and new, then reverse for the next seed. Each pair uses one worker.
    random.Random(41865).shuffle(styles)
    cases = [(s, seed, 'old' if (i + j) % 2 == 0 else 'new')
             for j, seed in enumerate(args.seeds) for i, s in enumerate(styles)]
    rows = []
    with ThreadPoolExecutor(args.jobs) as pool, (args.out / 'pairs.tsv').open('w', encoding='utf-8') as f:
        for i, row in enumerate(pool.map(paired, cases), 1):
            if i == 1:
                writer = csv.DictWriter(f, fieldnames=row.keys(), delimiter='\t', lineterminator='\n')
                writer.writeheader()
            writer.writerow(row)
            rows.append(row)
            if i % 10 == 0 or i == len(cases):
                print(f'{i}/{len(cases)}', flush=True)
                f.flush()
    if signatures != {v: signature(inp) for v, inp in inputs.items()}:
        raise RuntimeError('Engine or bank changed during the benchmark. Run with frozen copies.')
    result = dict(styles=len(styles), seeds=args.seeds, seconds=args.seconds, warmup=args.warmup, jobs=args.jobs,
                  machine=platform.platform(), input_sha256=signatures, results=report(rows, styles))
    text = json.dumps(result, indent=2)
    (args.out / 'summary.json').write_text(text + '\n', encoding='utf-8')
    print(text)


if __name__ == '__main__':
    main()

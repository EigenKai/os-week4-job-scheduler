#!/usr/bin/env python3
"""Plot validated summaries for may-a and may-b."""
import csv
from pathlib import Path
import sys

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[1]
THREADS = (1, 2, 4, 8)
CPUS = (1, 2, 4)
SIZES = {'09284bcb8d0d3932': 65, 'b93dafc2091a2325': 1536}


def read_results(path):
    with path.open(newline='') as stream:
        rows = list(csv.DictReader(stream))
    data = {}
    sizes = set()
    for row in rows:
        if None in row or any(value is None for value in row.values()):
            raise ValueError(f'{path}: malformed CSV row')
        key = (int(row['vcpus']), int(row['threads']))
        if key in data:
            raise ValueError(f'{path}: duplicate configuration')
        sizes.add(SIZES[row['checksum']])
        values = tuple(float(row[name]) for name in ('median_elapsed_s', 'speedup'))
        if any(not 0 < value < float('inf') for value in values):
            raise ValueError(f'{path}: invalid elapsed time or speedup')
        data[key] = values
    if set(data) != {(p, t) for p in CPUS for t in THREADS} or len(sizes) != 1:
        raise ValueError(f'{path}: expected 12 configurations with the same N')
    return data, sizes.pop()


def main():
    machines = {}
    for machine in ('may-a', 'may-b'):
        path = ROOT / 'results' / machine / 'results.csv'
        if path.exists():
            machines[machine] = read_results(path)
    if not machines:
        raise ValueError('No results.csv found for may-a or may-b')
    if len({size for _, size in machines.values()}) > 1:
        raise ValueError('Both machines must use the same N')
    plt.rcParams.update({'font.size': 13})
    for machine, (data, size) in machines.items():
        fig, ax = plt.subplots(figsize=(9, 6), layout='constrained')
        for p in CPUS:
            ax.plot(THREADS, [data[p, t][0] for t in THREADS], marker='o',
                    label=f'{p} vCPU' + ('s' if p != 1 else ''))
        ax.set(title=f'{machine} — N = {size}', xlabel='Threads',
               ylabel='Median elapsed time (s)', xticks=THREADS)
        ax.grid(alpha=0.3)
        ax.legend()
        fig.savefig(ROOT / 'results' / machine / 'elapsed_vs_threads.png', dpi=150)
        plt.close(fig)
    if len(machines) == 2:
        fig, axes = plt.subplots(1, 3, figsize=(16, 5), layout='constrained')
        for p, ax in zip(CPUS, axes):
            for machine, (data, _) in machines.items():
                ax.plot(THREADS, [data[p, t][1] for t in THREADS], marker='o',
                        label='Machine A' if machine == 'may-a' else 'Machine B')
            ax.plot(THREADS, [min(t, p) for t in THREADS], '--', label='Ideal: min(t, p)')
            ax.set(title=f'{p} vCPU' + ('s' if p != 1 else ''),
                   xlabel='Threads', ylabel='Speedup', xticks=THREADS)
            ax.grid(alpha=0.3)
            ax.legend()
        fig.savefig(ROOT / 'results' / 'compare_machines.png', dpi=150)
        plt.close(fig)


if __name__ == '__main__':
    try:
        if len(sys.argv) != 1:
            raise ValueError('Usage: python3 scripts/plot.py')
        main()
    except (OSError, ValueError, KeyError) as error:
        print(f'Error: {error}', file=sys.stderr)
        sys.exit(1)

#!/usr/bin/env python3
"""Validate three runs per configuration and summarize their measurements."""
import csv
from pathlib import Path
import statistics
import sys

ROOT = Path(__file__).resolve().parents[1]
CHECKSUMS = {65: '09284bcb8d0d3932', 1536: 'b93dafc2091a2325'}
KEYS = ('matrix_size', 'threads', 'checksum', 'elapsed_s', 'cpu_s',
        'voluntary_switches', 'involuntary_switches')


def read_runs(path, threads):
    lines = path.read_text().splitlines()
    if len(lines) != 21:
        raise ValueError(f'{path}: expected exactly three seven-line runs')
    runs = []
    for offset in range(0, 21, 7):
        run = {}
        for key, line in zip(KEYS, lines[offset:offset + 7]):
            name, sep, value = line.partition('=')
            if not sep or name != key:
                raise ValueError(f'{path}: expected {key}=value')
            run[key] = value if key == 'checksum' else (
                float(value) if key in ('elapsed_s', 'cpu_s') else int(value))
        if run['threads'] != threads:
            raise ValueError(f'{path}: threads disagree with filename')
        for key in KEYS[3:]:
            if not 0 <= run[key] < float('inf'):
                raise ValueError(f'{path}: invalid {key}')
        if run['elapsed_s'] == 0:
            raise ValueError(f'{path}: elapsed_s must be positive')
        runs.append(run)
    return runs


def summarize(machine):
    if not machine or Path(machine).name != machine or machine in ('.', '..'):
        raise ValueError('expected a machine directory name')
    with (ROOT / 'results_template.csv').open(newline='') as stream:
        reader = csv.DictReader(stream)
        fields = reader.fieldnames
        configs = [(int(row['vcpus']), int(row['threads'])) for row in reader]
    rows = []
    elapsed_medians = {}
    sizes = set()
    for cpus, threads in configs:
        path = ROOT / 'results' / machine / 'raw' / f'cpu{cpus}_thr{threads}.txt'
        runs = read_runs(path, threads)
        for run in runs:
            sizes.add(run['matrix_size'])
            if run['checksum'] != CHECKSUMS.get(run['matrix_size']):
                raise ValueError(f'{path}: unknown matrix size or incorrect checksum')
        row = dict(vcpus=cpus, threads=threads, checksum=runs[0]['checksum'])
        for index, run in enumerate(runs, 1):
            row[f'elapsed_s_run{index}'] = f"{run['elapsed_s']:.6f}"
        for key in KEYS[3:]:
            median = statistics.median(run[key] for run in runs)
            row[f'median_{key}'] = f'{median:.6f}' if key.endswith('_s') else str(median)
        elapsed_medians[cpus, threads] = statistics.median(run['elapsed_s'] for run in runs)
        rows.append(row)
    if len(sizes) != 1:
        raise ValueError('matrix_size must match across all runs')
    for row in rows:
        row['speedup'] = f"{elapsed_medians[row['vcpus'], 1] / elapsed_medians[row['vcpus'], row['threads']]:.2f}"
    output = ROOT / 'results' / machine / 'results.csv'
    with output.open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)
    print(output.read_text(), end='')


if __name__ == '__main__':
    try:
        if len(sys.argv) != 2:
            raise ValueError('Usage: python3 scripts/summarize.py <machine>')
        summarize(sys.argv[1])
    except (OSError, ValueError, KeyError) as error:
        print(f'Error: {error}', file=sys.stderr)
        sys.exit(1)

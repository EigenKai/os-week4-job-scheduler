#!/usr/bin/env bash
# Run the 4 thread counts x 3 repetitions for the current vCPU setting.
# Usage: scripts/run_experiments.sh <may-a|may-b|thu> [N]   (N defaults to 1536)
set -euo pipefail                 # pipefail: a failing ./matmul inside "| tee" stops the script
cd "$(dirname "$0")/.."           # always run from the repo root

usage() {
  echo "usage: scripts/run_experiments.sh <may-a|may-b|thu> [N]" >&2
  exit 1
}

# 1. Arguments
[ $# -ge 1 ] && [ $# -le 2 ] || usage
may="$1"
case "$may" in
  may-a|may-b|thu) ;;
  *) usage ;;
esac
N="${2:-1536}"
case "$N" in
  ''|0*|*[!0-9]*) echo "error: N must be a positive integer, got '$N'" >&2; exit 1 ;;
esac

# 2. vCPU count: the assignment only uses 1, 2 and 4
p=$(nproc)
case "$p" in
  1|2|4) ;;
  *) echo "error: nproc=$p, but the experiment uses only 1, 2 or 4 vCPUs" >&2; exit 1 ;;
esac

# 3. Build (the Makefile itself must not be changed)
make

# 4. Never overwrite existing measurements
raw="results/$may/raw"
if [ -e "$raw/cpu${p}_thr1.txt" ]; then
  echo "error: $raw/cpu${p}_thr1.txt already exists; delete it yourself (and note why) to re-measure" >&2
  exit 1
fi

# 5. Record the CPU configuration
mkdir -p "$raw"
lscpu > "$raw/lscpu_cpu${p}.txt"

# 6. Run 1, 2, 4, 8 threads, 3 times each, with the assignment's exact command
for t in 1 2 4 8; do
  out="$raw/cpu${p}_thr${t}.txt"
  for r in 1 2 3; do ./matmul "$N" "$t"; done | tee "$out"

  # 7. Check: 21 lines (3 runs x 7 fields) and 3 identical checksums
  lines=$(wc -l < "$out")
  if [ "$lines" -ne 21 ]; then
    echo "error: $out has $lines lines, expected 21" >&2
    exit 1
  fi
  n_sum=$(grep -c '^checksum=' "$out" || true)
  n_distinct=$(grep '^checksum=' "$out" | sort -u | wc -l)
  if [ "$n_sum" -ne 3 ] || [ "$n_distinct" -ne 1 ]; then
    echo "error: $out: expected 3 identical checksum lines, got $n_sum lines, $n_distinct distinct" >&2
    exit 1
  fi
done

echo "done: 4 files in $raw for $p vCPU(s), N=$N"
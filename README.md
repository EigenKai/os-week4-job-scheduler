# Week 4: Mini Background Job Scheduler in C

Group exercise for CO2018 Operating Systems Lab (Lab 4). A C program reads background image-processing jobs from a CSV file, schedules and executes them on a pool of `pthread` workers under a selectable scheduling policy (`fifo`, `sjf`, `priority`, or `aging`), and reports waiting time, turnaround time, throughput, worker utilization, and starvation risk.

Task split, shared conventions, data structures, and the logical-time model are documented in [`docs/phan-cong-5-dau-viec.md`](docs/phan-cong-5-dau-viec.md). Read Section 2 of that document before editing any code.

Step-by-step guide for each member, including how to create branches and pull requests: [`docs/huong-dan/`](docs/huong-dan/00-quy-trinh-git-va-pr.md).

## Build

Requires a C compiler with POSIX threads (`gcc` or `clang`) and `make`:

```bash
make                # builds ./scheduler
make clean          # removes ./scheduler, object files, and test binaries
make test           # builds and runs tests/test_scheduler (Task 3)
```

Equivalent single-command compilation (matches the lab handout suggestion):

```bash
gcc -Wall -Wextra -O2 -pthread src/*.c -o scheduler
```

To check for data races with ThreadSanitizer (Task 2 verification):

```bash
gcc -fsanitize=thread -g -O1 -pthread src/*.c -o scheduler_tsan
```

## Usage

```bash
./scheduler <jobs.csv> <fifo|sjf|priority|aging> <workers>
```

- `<jobs.csv>`: path to a 6-column CSV file with mandatory header `job_id,seller_id,arrival_time,estimated_runtime,priority,job_type` (up to `MAX_JOBS = 256` jobs; smaller `priority` number means higher priority).
- `<policy>`: one of `fifo`, `sjf`, `priority`, `aging` (non-preemptive; `aging` reduces effective priority by 1 for every `AGING_INTERVAL = 2` ticks waited).
- `<workers>`: integer worker thread count in `[1, 64]`.
- Invalid arguments, unknown policies, out-of-range worker counts, or malformed CSV inputs print an error message (with line numbers for CSV errors) to `stderr` and exit with status `1`. Normal execution logs and summaries go to `stdout`.

Time simulation uses **Option 2 (Scaled Simulation)**: 1 logical time unit = `0.1 s` (`TIME_UNIT_US = 100000`), paced against absolute deadlines from `clock_gettime(CLOCK_MONOTONIC)` so timer drift does not accumulate across jobs.

### Examples

```bash
./scheduler workloads/sample.csv fifo 2
./scheduler workloads/workload_a.csv fifo 4
./scheduler workloads/workload_b.csv sjf 4
./scheduler workloads/workload_c.csv priority 4
./scheduler workloads/workload_c.csv aging 4
```

## Workloads

All workloads are stored under `workloads/` using seller IDs `A`–`D` and e-commerce image-processing job types (`resize`, `thumbnail`, `compress`, `policy_check`, `metadata_update`):

| File | Jobs | Characteristics | Targeted Effect |
|---|---|---|---|
| `workloads/sample.csv` | 6 | Verbatim 6-job example from Section 6 of the handout (`arrival_time` 0–5, runtime 1–10) | Hand-verified sanity check against the handout log (with 2 workers) |
| `workloads/workload_a.csv` | 20 | **Balanced:** runtimes 4–6, mixed priorities (1–3) uncorrelated with runtime, arrivals spread over `t = 0..14` | Baseline comparison; tests whether FIFO is already competitive when job sizes are uniform |
| `workloads/workload_b.csv` | 20 | **Mixed Short & Long:** 5 long jobs (runtime 15–20, IDs 1–5) and 6 short jobs (runtime 1–2, IDs 6–11) arrive together at `t = 0`, followed by 9 short jobs over `t = 2..10` | Exposes the **convoy effect** under FIFO, SJF's short-job speedup vs. long-job delay, and Aging's trade-off on long jobs |
| `workloads/workload_c.csv` | 20 | **Priority-Sensitive:** 4 medium-priority jobs (`p=2`, runtime 6) fill all 4 workers at `t = 0` while 4 low-priority jobs (`p=3`, runtime 3) queue at `t = 0`; 12 high-priority jobs (`p=1`, runtime 4) arrive at `t = 1..12` | Demonstrates Priority responsiveness, **starvation** of low-priority jobs, and starvation mitigation under Aging |
| `workloads/bad/*.csv` | 13 files | Malformed CSV fixtures (one distinct error per file: missing header, empty file, header only, missing/extra column, non-integer value, duplicate `job_id`, negative arrival/priority, zero runtime, oversized `seller_id`/`job_type`, > 256 jobs) | Verifies strict CSV validation and line-numbered `stderr` error reporting |

## Verification and Experiments

Once Tasks 2–5 are merged:

```bash
# Cross-check ./scheduler against tools/reference_sim.py across all workloads,
# policies, and worker counts (2, 4, 8), including repeatability checks (Task 4):
./scripts/check.sh

# Run the full experiment matrix, save logs to results/logs/, collect
# results/summary.csv, and record host info in results/machine.txt (Task 5):
./scripts/run_all.sh

# Generate comparison charts under figures/ (Task 5):
python3 scripts/plot.py
```

## Layout and File Ownership

| Path | Owner | Member | Content |
|---|---|---|---|
| `src/common.h` | Task 1 | Hoàng Phi Long (`@longquawns`) | Shared constants, types, and function declarations |
| `src/csv_parser.c` | Task 1 | Hoàng Phi Long (`@longquawns`) | `load_jobs`: validated CSV parser and `(arrival_time, job_id)` sort |
| `workloads/` | Task 1 | Hoàng Phi Long (`@longquawns`) | `sample.csv`, `workload_a.csv`, `workload_b.csv`, `workload_c.csv`, `bad/` |
| `Makefile`, `README.md` | Task 1 | Hoàng Phi Long (`@longquawns`) | Build targets (`all`, `clean`, `test`) and documentation |
| `docs/report/task1-input-workloads.md` | Task 1 | Hoàng Phi Long (`@longquawns`) | Report draft: input schema, parser validation, workload design |
| `src/worker_pool.c`, `src/main.c` | Task 2 | Lưu Trọng Hùng (`@Hungluu1702`) | Clock, submitter, dispatcher, worker loop, CLI entry point |
| `src/scheduler.c` | Task 3 | Hoàng Đình Vĩnh Khang (`@ggg-maker-pixel`) | Ready queue and the four scheduling policies |
| `tests/test_scheduler.c` | Task 3 | Hoàng Đình Vĩnh Khang (`@ggg-maker-pixel`) | Policy unit tests (`make test`) |
| `src/metrics.c` | Task 4 | Huỳnh Lương Anh Tú (`@AnhTu97ccmk`) | `print_summary` metrics and CSV/machine-readable output |
| `tools/reference_sim.py` | Task 4 | Huỳnh Lương Anh Tú (`@AnhTu97ccmk`) | Independent Python tick-by-tick reference simulator |
| `scripts/check.sh` | Task 4 | Huỳnh Lương Anh Tú (`@AnhTu97ccmk`) | Automated diff between `./scheduler` and `reference_sim.py` |
| `scripts/run_all.sh`, `scripts/plot.py` | Task 5 | Phạm Tuấn Anh (`@EigenKai`) | Experiment runner and plotting scripts |
| `results/`, `figures/` | Task 5 | Phạm Tuấn Anh (`@EigenKai`) | Execution logs, `summary.csv`, `machine.txt`, charts |
| `docs/report/latex/` | Task 5 | Phạm Tuấn Anh (`@EigenKai`) | Final LaTeX report (HCMUT template) |

Each member edits only the files owned by their task (except Task 1's initial stub commit for `src/*.c` so `make` builds from day one).

## Workflow: branch, pull request, review

`main` is protected. Nobody pushes to it directly, and only **@EigenKai (Tuấn Anh)** can merge:

1. `git switch main && git pull`, then `git switch -c task<N>-<topic>` (for example `task2-worker-pool`).
2. Commit on that branch using conventional commits (`feat:`, `fix:`, `docs:`, `test:`, `chore:`), then `git push -u origin HEAD`.
3. Open a pull request into `main` and request a review from **@EigenKai**.
4. Tuấn Anh reviews and merges. Do not merge your own PR.

Clone the repo outside Google Drive (for example under `~/Projects/`); Drive drops `Icon` files into `.git` and corrupts it.

AI assistants must follow the same rules; they are written out in [`AGENTS.md`](AGENTS.md), and `CLAUDE.md`, `GEMINI.md`, and `.github/copilot-instructions.md` point to it.

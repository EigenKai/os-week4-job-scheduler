# Week 4: Mini Background Job Scheduler in C

Group exercise for CO2018 Operating Systems Lab (Lab 4). A C program reads background jobs from a CSV file, runs them on a pool of `pthread` workers under a chosen scheduling policy (FIFO, SJF, Priority, Aging), and reports waiting time, turnaround time, throughput, worker utilization and starvation risk.

Task split, shared conventions and the time model: [`docs/phan-cong-5-dau-viec.md`](docs/phan-cong-5-dau-viec.md). Read section 2 of that file before writing code.

Step-by-step guide for each member, including how to create branches and pull requests: [`docs/huong-dan/`](docs/huong-dan/00-quy-trinh-git-va-pr.md).

## Layout

| Path | Owner | Content |
|---|---|---|
| `src/common.h` | Task 1 | Shared types and function declarations |
| `src/csv_parser.c` | Task 1 | `load_jobs` |
| `workloads/` | Task 1 | `sample.csv`, `workload_a.csv`, `workload_b.csv`, `workload_c.csv`, `bad/` |
| `Makefile`, `README.md` | Task 1 | `all`, `clean`, `test` |
| `src/worker_pool.c`, `src/main.c` | Task 2 | Clock, submitter, dispatcher, worker loop, `main` |
| `src/scheduler.c` | Task 3 | Ready queue and the four policies |
| `tests/test_scheduler.c` | Task 3 | Policy unit tests |
| `src/metrics.c` | Task 4 | `print_summary` |
| `tools/reference_sim.py` | Task 4 | Independent Python reference simulator |
| `scripts/check.sh` | Task 4 | Compares `./scheduler` with the reference |
| `scripts/run_all.sh`, `scripts/plot.py` | Task 5 | Experiments and charts |
| `results/`, `figures/` | Task 5 | Logs, `summary.csv`, plots |
| `docs/report/latex/` | Task 5 | Report (HCMUT template) |

Each person edits only the files they own.

## Workflow: branch, pull request, review

`main` is protected. Nobody pushes to it directly, and only **@EigenKai (Tuấn Anh)** can merge:

1. `git switch main && git pull`, then `git switch -c task<N>-<topic>` (for example `task2-worker-pool`).
2. Commit on that branch, then `git push -u origin HEAD`.
3. Open a pull request into `main` and request a review from **@EigenKai**.
4. Tuấn Anh reviews and merges. Do not merge your own PR.

Clone the repo outside Google Drive (for example under `~/Projects/`); Drive drops `Icon` files into `.git` and corrupts it.

AI assistants must follow the same rules; they are written out in [`AGENTS.md`](AGENTS.md), and `CLAUDE.md`, `GEMINI.md` and `.github/copilot-instructions.md` point to it.

## Build and run

*To be filled in by Task 1.* Planned usage:

```bash
make
./scheduler workloads/workload_a.csv fifo 4
```

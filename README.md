# Week 4: CPU and Thread Performance

Group exercise for the CO2018 Operating Systems Lab (Lab 4). A CPU-bound matrix multiplication (`C = A × B`, N × N) is split across POSIX threads, and the group measures how the number of computing threads (1, 2, 4, 8) and the number of VM vCPUs (1, 2, 4) affect elapsed time, CPU time and context switches. The twelve configurations are measured on two different host machines.

The assignment was changed on 30 November 2026. The earlier job-scheduler assignment is kept at the tag `job-scheduler-final`.

- Task split and shared conventions: [`docs/phan-cong-5-dau-viec.md`](docs/phan-cong-5-dau-viec.md)
- Step-by-step guide for each member: [`docs/huong-dan/`](docs/huong-dan/00-quy-trinh-git-va-pr.md)
- Original starter README: [`docs/starter-README.md`](docs/starter-README.md)

## Build and run (Ubuntu)

```bash
make
./matmul 65 1        # checksum=09284bcb8d0d3932
./matmul 1536 4
```

Arguments: matrix size N (1–4096) and number of computing threads (1–32, at most N). The program builds only on Linux.

`matmul.c`, `Makefile` and `results_template.csv` come from `Lab4_CPU_Thread_Starter.zip`. Only `run_work()` and the worker code above it may change. Input generation, the multiplication kernel, the checksum, the timing code and the compiler flags stay as provided.

## Layout

| Path | Contents | Owner |
|---|---|---|
| `matmul.c` | starter program; `run_work()` uses pthreads | Task 1 |
| `scripts/run_experiments.sh` | runs 1/2/4/8 threads × 3 runs on the current vCPU count | Task 2 |
| `results/may-a/`, `results/may-b/` | raw outputs, VM configuration, `results.csv` and graph for each host | Tasks 2, 1, 3 |
| `scripts/summarize.py`, `scripts/plot.py` | medians, speedup, graphs | Task 3 |
| `results/compare_machines.png` | speedup of the two hosts side by side | Task 3 |
| `docs/predictions.md`, `docs/discussion.md` | predictions made before measuring; answers to the discussion questions | Task 4 |
| `docs/demo.md` | demonstration plan | Task 5 |

Rules for every contributor, human or AI: [`AGENTS.md`](AGENTS.md).

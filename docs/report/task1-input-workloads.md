# Input Format, CSV Parser, and Experimental Workloads

*(Report contribution for Task 1 — suitable for inclusion in System Design and Experiment Setup.)*

## Input Format and CSV Parser Design

The scheduler reads job traces from plain-text CSV files following a fixed six-column schema:

```text
job_id,seller_id,arrival_time,estimated_runtime,priority,job_type
```

Each row represents a single background image-processing request submitted by an e-commerce seller (`A`–`D`) with a descriptive task label (`resize`, `thumbnail`, `compress`, `policy_check`, or `metadata_update`). The four numeric columns specify a unique integer `job_id`, the logical arrival tick `arrival_time` ($\ge 0$), the execution duration `estimated_runtime` in logical time units ($\ge 1$), and an integer `priority` ($\ge 0$), where a smaller value indicates higher urgency (e.g., priority `1` outranks priority `3`).

The parser (`load_jobs` in `src/csv_parser.c`) enforces strict input validation before simulation starts so that malformed traces fail fast with diagnostic messages (including 1-based file line numbers) printed to `stderr`:

- **Structural checks:** A matching six-column header is mandatory; empty files, header-only files, and rows with fewer or more than six comma-separated fields are rejected. Blank lines and trailing `\r` characters (CRLF files authored on Windows) are stripped gracefully.
- **Type and domain checks:** Integer columns are parsed strictly via `strtol` (rejecting non-numeric text and integer overflow). Duplicate `job_id` values, negative `arrival_time` or `priority`, `estimated_runtime < 1`, empty string fields, field lengths exceeding `job_t` buffers (`seller_id[32]`, `job_type[64]`), and inputs exceeding `MAX_JOBS` (256) are all caught and reported with the offending line number.
- **Deterministic normalization:** Valid jobs are initialized to `JOB_WAITING` (`worker_id = -1`) and sorted by `(arrival_time, job_id)`. This canonical ordering guarantees that the submitter thread and tie-breaking logic behave identically regardless of row ordering in the input file. A dedicated suite of 13 malformed CSV fixtures under `workloads/bad/` (one error condition per file) verifies every validation path.

## Experimental Workload Design

In addition to `workloads/sample.csv` (the 6-job trace from Section 6 of the handout, used for hand-verified correctness checks with 2 workers), three 20-job workloads were constructed to isolate distinct OS scheduling trade-offs across the four policies (FIFO, SJF, Priority, and Aging) with 4 workers as the primary configuration:

| Workload | Jobs | Arrival Span | Runtime Range | Priority Distribution | Primary Phenomenon Tested |
|---|---:|---|---|---|---|
| **A (Balanced)** | 20 | `t = 0..14` | 4–6 (total 101, avg 5.05) | Mixed `1, 2, 3` (uncorrelated with runtime) | Baseline fairness when job lengths are nearly uniform |
| **B (Mixed Short & Long)** | 20 | `t = 0` (11 jobs), `t = 2..10` (9 jobs) | 5 long: 15–20; 15 short: 1–2 (total 109, avg 5.45) | Mixed `1, 2, 3` across both short and long jobs | FIFO **convoy effect**; SJF short-job gain vs. long-job delay; Aging trade-off |
| **C (Priority-Sensitive)** | 20 | `t = 0` (8 jobs), `t = 1..12` (12 jobs) | `p=2`: 6; `p=3`: 3; `p=1`: 4 (total 84, avg 4.20) | 4×`p=2`, 4×`p=3` at `t=0`; 12×`p=1` at `t=1..12` | Priority responsiveness, low-priority **starvation**, and Aging mitigation |

- **Workload A (Balanced Workload)** models steady traffic with low runtime variance (4–6 units) and staggered arrivals across `t = 0..14`. Because no job dominates worker time, it serves as a control workload to evaluate whether simple FIFO already achieves competitive waiting and turnaround times, and whether Priority scheduling introduces unnecessary waiting penalties for priority-3 jobs without meaningful throughput gains.
- **Workload B (Mixed Short and Long Jobs)** deliberately places 5 long jobs (runtimes 15–20, bearing lower `job_id`s 1–5) together with 6 short jobs (runtimes 1–2, IDs 6–11) at `t = 0`, followed by 9 additional short jobs arriving over `t = 2..10`. Ensuring long and short jobs coexist in the ready queue from tick 0 is essential: if long jobs arrived into an empty queue alone, every non-preemptive policy would dispatch them immediately. Under this design, FIFO dispatches the long jobs first and forces the short jobs to wait behind them (the classical **convoy effect**), whereas SJF prioritizes the short jobs first at the cost of postponing long jobs. Furthermore, because long jobs wait while short jobs execute, Workload B also probes whether Aging's priority boost inadvertently promotes waiting long jobs ahead of incoming short jobs.
- **Workload C (Priority-Sensitive Workload)** fills all 4 workers at `t = 0` with four medium-priority (`p = 2`, runtime 6) jobs while four low-priority (`p = 3`, runtime 3) jobs enter the ready queue at the same tick. Starting at `t = 1`, a continuous stream of twelve high-priority (`p = 1`, runtime 4) jobs arrives—one per tick through `t = 12`. Once the initial `p = 2` jobs finish at `t = 6`, strict Priority Scheduling repeatedly prefers newly arrived `p = 1` jobs, starving the queued `p = 3` jobs until the high-priority burst drains. Running Aging (`AGING_INTERVAL = 2`) on the same trace tests how dynamically lowering effective priority with waiting time bounds maximum waiting time and reduces starvation risk.

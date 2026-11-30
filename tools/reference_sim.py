#!/usr/bin/env python3
"""Independent event-driven reference simulator for the mini job scheduler."""

import csv
import os
import sys
from dataclasses import dataclass

MAX_JOBS = 256
MAX_WORKERS = 64
AGING_INTERVAL = 2

POLICY_NAMES = {
    "fifo": "FIFO",
    "sjf": "SJF",
    "priority": "Priority",
    "aging": "Aging",
}


@dataclass
class Job:
    job_id: int
    seller_id: str
    arrival_time: int
    estimated_runtime: int
    priority: int
    job_type: str
    start_time: int = -1
    finish_time: int = -1

    @property
    def waiting(self) -> int:
        return self.start_time - self.arrival_time

    @property
    def turnaround(self) -> int:
        return self.finish_time - self.arrival_time


def load_jobs(csv_path: str) -> list[Job]:
    """Load and validate jobs from a CSV file, sorted by (arrival_time, job_id)."""
    jobs: list[Job] = []
    seen_ids: set[int] = set()
    header_seen = False

    try:
        with open(csv_path, newline="", encoding="utf-8") as f:
            reader = csv.reader(f)
            for line_no, row in enumerate(reader, start=1):
                if not row or (len(row) == 1 and not row[0].strip()):
                    continue

                if not header_seen:
                    if len(row) != 6:
                        raise ValueError(
                            f"{csv_path}:{line_no}: header must have 6 columns, got {len(row)}"
                        )
                    header_seen = True
                    continue

                if len(row) != 6:
                    raise ValueError(
                        f"{csv_path}:{line_no}: expected 6 columns, got {len(row)}"
                    )

                if len(jobs) >= MAX_JOBS:
                    raise ValueError(
                        f"{csv_path}:{line_no}: exceeds MAX_JOBS ({MAX_JOBS})"
                    )

                raw_id, seller_id, raw_arr, raw_run, raw_prio, job_type = [
                    col.strip() for col in row
                ]

                try:
                    job_id = int(raw_id)
                    arrival_time = int(raw_arr)
                    estimated_runtime = int(raw_run)
                    priority = int(raw_prio)
                except ValueError as exc:
                    raise ValueError(
                        f"{csv_path}:{line_no}: invalid integer field ({exc})"
                    ) from exc

                if job_id in seen_ids:
                    raise ValueError(
                        f"{csv_path}:{line_no}: duplicate job_id {job_id}"
                    )
                if arrival_time < 0:
                    raise ValueError(
                        f"{csv_path}:{line_no}: arrival_time must be >= 0"
                    )
                if estimated_runtime < 1:
                    raise ValueError(
                        f"{csv_path}:{line_no}: estimated_runtime must be >= 1"
                    )
                if priority < 0:
                    raise ValueError(
                        f"{csv_path}:{line_no}: priority must be >= 0"
                    )

                seen_ids.add(job_id)
                jobs.append(
                    Job(
                        job_id=job_id,
                        seller_id=seller_id,
                        arrival_time=arrival_time,
                        estimated_runtime=estimated_runtime,
                        priority=priority,
                        job_type=job_type,
                    )
                )
    except OSError as exc:
        raise ValueError(f"cannot open '{csv_path}': {exc}") from exc

    if not header_seen or not jobs:
        raise ValueError(f"{csv_path}: no jobs found")

    jobs.sort(key=lambda j: (j.arrival_time, j.job_id))
    return jobs


def policy_key(job: Job, policy: str, now: int) -> tuple[int, ...]:
    """Return comparison key for the given scheduling policy at logical tick `now`."""
    if policy == "fifo":
        return (job.arrival_time, job.job_id)
    if policy == "sjf":
        return (job.estimated_runtime, job.arrival_time, job.job_id)
    if policy == "priority":
        return (job.priority, job.arrival_time, job.job_id)
    if policy == "aging":
        eff_priority = job.priority - (now - job.arrival_time) // AGING_INTERVAL
        return (eff_priority, job.arrival_time, job.job_id)
    raise ValueError(f"unknown policy: {policy}")


def simulate(jobs: list[Job], policy: str, n_workers: int) -> None:
    """Run event-driven discrete-tick simulation in place on `jobs`."""
    t = 0
    free_workers = n_workers
    running: list[Job] = []
    ready: list[Job] = []
    next_arrival_idx = 0
    n_jobs = len(jobs)
    done_count = 0

    while done_count < n_jobs:
        # 1. Reclaim workers whose jobs finish at tick t.
        if running:
            still_running: list[Job] = []
            for job in running:
                if job.finish_time == t:
                    free_workers += 1
                    done_count += 1
                else:
                    still_running.append(job)
            running = still_running

        if done_count == n_jobs:
            break

        # 2. Admit all jobs with arrival_time <= t into the ready queue.
        while next_arrival_idx < n_jobs and jobs[next_arrival_idx].arrival_time <= t:
            ready.append(jobs[next_arrival_idx])
            next_arrival_idx += 1

        # 3. Dispatch jobs while workers are free and ready queue is non-empty.
        while free_workers > 0 and ready:
            best_idx = min(
                range(len(ready)),
                key=lambda idx: policy_key(ready[idx], policy, t),
            )
            chosen = ready.pop(best_idx)
            chosen.start_time = t
            chosen.finish_time = t + chosen.estimated_runtime
            running.append(chosen)
            free_workers -= 1

        # 4. Advance t to the next event (earliest finish or next arrival).
        next_events: list[int] = []
        if running:
            next_events.append(min(job.finish_time for job in running))
        if next_arrival_idx < n_jobs:
            next_events.append(jobs[next_arrival_idx].arrival_time)

        if not next_events:
            break
        t = min(next_events)


def print_results(csv_path: str, policy: str, n_workers: int, jobs: list[Job]) -> None:
    """Print JOB rows (sorted by job_id) and the summary RESULT row."""
    jobs_by_id = sorted(jobs, key=lambda j: j.job_id)
    n_jobs = len(jobs_by_id)
    total_time = max(j.finish_time for j in jobs_by_id)
    total_wait = sum(j.waiting for j in jobs_by_id)
    total_tat = sum(j.turnaround for j in jobs_by_id)
    total_runtime = sum(j.estimated_runtime for j in jobs_by_id)

    avg_wait = total_wait / n_jobs
    avg_tat = total_tat / n_jobs
    throughput = n_jobs / total_time if total_time > 0 else 0.0
    util = (total_runtime / (n_workers * total_time)) * 100.0 if total_time > 0 else 0.0

    # Integer comparison avoids floating-point rounding drift between C and Python.
    starvation_count = sum(1 for j in jobs_by_id if j.waiting * n_jobs > 2 * total_runtime)
    max_wait = max(j.waiting for j in jobs_by_id)

    print("JOB,id,arrival,runtime,priority,start,finish,waiting,turnaround")
    for j in jobs_by_id:
        print(
            f"JOB,{j.job_id},{j.arrival_time},{j.estimated_runtime},"
            f"{j.priority},{j.start_time},{j.finish_time},{j.waiting},{j.turnaround}"
        )

    csv_name = os.path.basename(csv_path)
    print(
        f"RESULT,{csv_name},{POLICY_NAMES[policy]},{n_workers},{n_jobs},"
        f"{total_time},{avg_wait:.2f},{avg_tat:.2f},{throughput:.3f},"
        f"{util:.2f},{starvation_count},{max_wait}"
    )


def main(argv: list[str]) -> int:
    if len(argv) != 4:
        print(
            f"Usage: {argv[0]} <jobs.csv> <fifo|sjf|priority|aging> <workers>",
            file=sys.stderr,
        )
        return 1

    csv_path = argv[1]
    policy = argv[2]
    raw_workers = argv[3]

    if policy not in POLICY_NAMES:
        print(
            f"Error: invalid policy '{policy}' (expected fifo, sjf, priority, aging)",
            file=sys.stderr,
        )
        return 1

    try:
        n_workers = int(raw_workers)
    except ValueError:
        print(f"Error: invalid workers count '{raw_workers}'", file=sys.stderr)
        return 1

    if not (1 <= n_workers <= MAX_WORKERS):
        print(
            f"Error: workers must be between 1 and {MAX_WORKERS}, got {n_workers}",
            file=sys.stderr,
        )
        return 1

    try:
        jobs = load_jobs(csv_path)
    except ValueError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1

    simulate(jobs, policy, n_workers)
    print_results(csv_path, policy, n_workers, jobs)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

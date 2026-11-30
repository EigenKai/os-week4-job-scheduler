# Task 2: Worker pool and synchronization

## Critical section

All shared scheduling state lives in `src/worker_pool.c` and is protected by one mutex, `queue_mutex`: the ready queue, the index `next_arrival` of the next job to admit, each job's `status`, `start_time`, `finish_time` and `worker_id`, and each worker's `busy_time`. The critical sections are `admit_arrivals`, `scheduler_get_next_job`, `dispatcher_assign_job` and the update after a job finishes. The "starts" and "finishes" log lines are printed while holding the lock, so lines from different workers never interleave.

## Sleeping instead of busy-waiting

An idle worker blocks in `pthread_cond_wait(&job_available, &queue_mutex)`, which releases the mutex while it sleeps. The submitter (the main thread) calls `pthread_cond_broadcast` at every distinct arrival tick and once more after the last job, so every idle worker wakes up and either takes a job or sees that nothing is left and exits. The wait is inside `while (ready_queue_size() == 0)`, not `if`, because a woken worker can still find the queue empty (another worker took the job first). Busy-waiting would burn CPU time and keep taking the lock for nothing.

## Running a job outside the lock

A worker "runs" a job with `sleep_until_tick(job->finish_time)` only after `pthread_mutex_unlock`. If it slept while holding the lock, no other worker could pick a job and the submitter could not admit arrivals, so the pool would behave like a single worker.

## Mapping to OS concepts

| This program | OS concept |
|---|---|
| `scheduler_get_next_job` | CPU scheduler (decides which job runs next) |
| `dispatcher_assign_job` | Dispatcher (activates the job on a worker) |
| `worker_loop` thread | CPU core |
| Ready queue | Ready queue |
| `pthread_cond_wait` / `pthread_cond_broadcast` | Block / wake-up |

## Differences from the handout

Instead of `usleep(runtime * 100000)`, a worker sleeps until an absolute time `t0 + tick × 0.1 s` with `nanosleep`. Relative sleeps only promise *at least* the requested time, so small delays add up over many jobs; absolute targets do not drift. Job times are logical integers: the current tick `now` is read once per lock hold (`job->finish_time` after finishing a job, `sim_now()` after waking up) and passed to both `scheduler_get_next_job` and `dispatcher_assign_job`.

## Evidence

- `./scheduler workloads/sample.csv fifo 2`: Jobs 1–6 run 0→8, 1→3, 3→4, 4→10, 8→11, 10→20, every start at or after its arrival.
- 1, 2, 4 and 64 workers: all runs finish, extra workers exit on their own.
- ThreadSanitizer (`gcc -fsanitize=thread`) on `sample`, `workload_a`, `workload_b`, `workload_c` with 4 workers: 0 warnings.
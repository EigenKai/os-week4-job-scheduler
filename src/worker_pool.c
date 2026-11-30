#include <stddef.h>
#include "common.h"

/* Stub implementation — to be replaced by Task 2 */

int sim_now(void) {
    return 0;
}

void sleep_until_tick(int tick) {
    (void)tick;
}

void dispatcher_assign_job(worker_t *worker, job_t *job, int now) {
    (void)worker;
    (void)job;
    (void)now;
}

void *worker_loop(void *arg) {
    (void)arg;
    return NULL;
}

void run_simulation(job_t *jobs, int n, policy_t policy, int n_workers, worker_t *workers) {
    (void)jobs;
    (void)n;
    (void)policy;
    (void)n_workers;
    (void)workers;
}

#ifndef COMMON_H
#define COMMON_H

#include <pthread.h>

#define TIME_UNIT_US   100000    /* Option 2: 1 time unit = 0.1 s */
#define MAX_JOBS       256
#define MAX_WORKERS    64
#ifndef AGING_INTERVAL
#define AGING_INTERVAL 2         /* every 2 ticks waiting lowers effective priority by 1 */
#endif

typedef enum {
    JOB_WAITING,
    JOB_RUNNING,
    JOB_DONE
} job_status_t;

typedef enum {
    POLICY_FIFO,
    POLICY_SJF,
    POLICY_PRIORITY,
    POLICY_AGING
} policy_t;

typedef struct {
    int job_id;
    char seller_id[32];
    int arrival_time;
    int estimated_runtime;
    int priority;
    char job_type[64];
    int start_time;
    int finish_time;
    job_status_t status;
    int worker_id;               /* worker running this job, -1 before running */
} job_t;

typedef struct {
    int worker_id;
    pthread_t thread;
    int busy_time;               /* total runtime executed */
} worker_t;

/* csv_parser.c — Task 1 */
int load_jobs(const char *path, job_t *jobs, int max_jobs);   /* returns job count, -1 on error */

/* scheduler.c — Task 3; all queue functions must be called while holding queue_mutex */
void        ready_queue_push(job_t *job);
int         ready_queue_size(void);
job_t      *scheduler_get_next_job(policy_t policy, int now); /* pops from queue, NULL if empty */
int         parse_policy(const char *s, policy_t *out);       /* 0 if valid */
const char *policy_name(policy_t p);                          /* "FIFO", "SJF", "Priority", "Aging" */

/* worker_pool.c — Task 2 */
int   sim_now(void);                                          /* elapsed ticks since start, rounded */
void  sleep_until_tick(int tick);                             /* sleep until absolute t0 + tick units */
void  dispatcher_assign_job(worker_t *worker, job_t *job, int now);
void *worker_loop(void *arg);
void  run_simulation(job_t *jobs, int n, policy_t policy, int n_workers, worker_t *workers);

/* metrics.c — Task 4 */
void print_summary(const char *csv_path, policy_t policy, const job_t *jobs, int n,
                   const worker_t *workers, int n_workers);

#endif /* COMMON_H */

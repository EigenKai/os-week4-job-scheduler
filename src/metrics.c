#include "common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int cmp_job_by_id(const void *a, const void *b) {
    const job_t *ja = (const job_t *)a;
    const job_t *jb = (const job_t *)b;
    return (ja->job_id > jb->job_id) - (ja->job_id < jb->job_id);
}

static int cmp_int_asc(const void *a, const void *b) {
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    return (ia > ib) - (ia < ib);
}

static const char *base_filename(const char *path) {
    if (path == NULL) {
        return "";
    }
    const char *fwd = strrchr(path, '/');
    const char *bwd = strrchr(path, '\\');
    const char *sep = fwd;
    if (bwd != NULL && (sep == NULL || bwd > sep)) {
        sep = bwd;
    }
    return sep != NULL ? sep + 1 : path;
}

void print_summary(const char *csv_path, policy_t policy, const job_t *jobs, int n,
                   const worker_t *workers, int n_workers) {
    (void)workers;

    if (jobs == NULL || n <= 0) {
        return;
    }

    job_t *sorted = malloc((size_t)n * sizeof(job_t));
    int *prios = malloc((size_t)n * sizeof(int));
    if (sorted == NULL || prios == NULL) {
        free(sorted);
        free(prios);
        fprintf(stderr, "Error: out of memory in print_summary\n");
        return;
    }

    memcpy(sorted, jobs, (size_t)n * sizeof(job_t));
    qsort(sorted, (size_t)n, sizeof(job_t), cmp_job_by_id);

    int total_time = 0;
    long long total_wait = 0;
    long long total_tat = 0;
    long long total_runtime = 0;
    int n_prios = 0;

    for (int i = 0; i < n; i++) {
        int wait = sorted[i].start_time - sorted[i].arrival_time;
        int tat = sorted[i].finish_time - sorted[i].arrival_time;
        if (sorted[i].finish_time > total_time) {
            total_time = sorted[i].finish_time;
        }
        total_wait += wait;
        total_tat += tat;
        total_runtime += sorted[i].estimated_runtime;

        int seen = 0;
        for (int p = 0; p < n_prios; p++) {
            if (prios[p] == sorted[i].priority) {
                seen = 1;
                break;
            }
        }
        if (!seen) {
            prios[n_prios++] = sorted[i].priority;
        }
    }

    qsort(prios, (size_t)n_prios, sizeof(int), cmp_int_asc);

    int starvation_count = 0;
    int max_wait = -1;
    int max_wait_job_id = sorted[0].job_id;
    long long short_wait = 0;
    int short_count = 0;
    long long long_wait = 0;
    int long_count = 0;

    for (int i = 0; i < n; i++) {
        int wait = sorted[i].start_time - sorted[i].arrival_time;

        /* Integer comparison avoids floating-point rounding drift with Python. */
        if ((long long)wait * n > 2LL * total_runtime) {
            starvation_count++;
        }

        /* `sorted` is ordered by ascending job_id, so strict `>` keeps smallest id on tie. */
        if (wait > max_wait) {
            max_wait = wait;
            max_wait_job_id = sorted[i].job_id;
        }

        if ((long long)sorted[i].estimated_runtime * n <= total_runtime) {
            short_wait += wait;
            short_count++;
        } else {
            long_wait += wait;
            long_count++;
        }
    }

    double avg_wait = (double)total_wait / n;
    double avg_tat = (double)total_tat / n;
    double throughput = total_time > 0 ? (double)n / total_time : 0.0;
    double util = (total_time > 0 && n_workers > 0)
                      ? ((double)total_runtime / ((double)n_workers * total_time)) * 100.0
                      : 0.0;
    double starvation_threshold = (2.0 * (double)total_runtime) / n;
    double avg_short = short_count > 0 ? (double)short_wait / short_count : 0.0;
    double avg_long = long_count > 0 ? (double)long_wait / long_count : 0.0;

    printf("Policy: %s\n", policy_name(policy));
    printf("Workers: %d\n", n_workers);
    printf("Total jobs: %d\n", n);
    printf("Total simulation time: %d\n", total_time);
    printf("\n");
    printf("Average waiting time: %.2f\n", avg_wait);
    printf("Average turnaround time: %.2f\n", avg_tat);
    printf("Throughput: %.3f jobs/unit time\n", throughput);
    printf("Worker utilization: %.2f%%\n", util);
    printf("Starvation threshold: %.2f (2 x average runtime)\n", starvation_threshold);
    printf("Starvation-risk jobs: %d\n", starvation_count);
    printf("Max waiting time: %d (Job %d)\n", max_wait, max_wait_job_id);

    printf("Average waiting by priority:");
    for (int p = 0; p < n_prios; p++) {
        long long p_wait = 0;
        int p_count = 0;
        for (int i = 0; i < n; i++) {
            if (sorted[i].priority == prios[p]) {
                p_wait += sorted[i].start_time - sorted[i].arrival_time;
                p_count++;
            }
        }
        printf(" p%d=%.2f", prios[p], (double)p_wait / p_count);
    }
    printf("\n");

    printf("Average waiting short/long: short=%.2f long=%.2f\n", avg_short, avg_long);
    printf("\n");

    printf("JOB,id,arrival,runtime,priority,start,finish,waiting,turnaround\n");
    for (int i = 0; i < n; i++) {
        int wait = sorted[i].start_time - sorted[i].arrival_time;
        int tat = sorted[i].finish_time - sorted[i].arrival_time;
        printf("JOB,%d,%d,%d,%d,%d,%d,%d,%d\n",
               sorted[i].job_id,
               sorted[i].arrival_time,
               sorted[i].estimated_runtime,
               sorted[i].priority,
               sorted[i].start_time,
               sorted[i].finish_time,
               wait,
               tat);
    }

    printf("RESULT,%s,%s,%d,%d,%d,%.2f,%.2f,%.3f,%.2f,%d,%d\n",
           base_filename(csv_path),
           policy_name(policy),
           n_workers,
           n,
           total_time,
           avg_wait,
           avg_tat,
           throughput,
           util,
           starvation_count,
           max_wait);

    free(sorted);
    free(prios);
}

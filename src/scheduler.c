#include <stddef.h>
#include "common.h"

/* Stub implementation — to be replaced by Task 3 */

void ready_queue_push(job_t *job) {
    (void)job;
}

int ready_queue_size(void) {
    return 0;
}

job_t *scheduler_get_next_job(policy_t policy, int now) {
    (void)policy;
    (void)now;
    return NULL;
}

int parse_policy(const char *s, policy_t *out) {
    (void)s;
    (void)out;
    return -1;
}

const char *policy_name(policy_t p) {
    (void)p;
    return "UNKNOWN";
}

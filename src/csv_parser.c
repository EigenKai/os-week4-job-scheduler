#include "common.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CSV_LINE_BUF 1024
#define CSV_NUM_COLS 6

static const char *const EXPECTED_HEADER[CSV_NUM_COLS] = {
    "job_id",
    "seller_id",
    "arrival_time",
    "estimated_runtime",
    "priority",
    "job_type"
};

static char *trim_whitespace(char *s) {
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
    return s;
}

static int is_blank_line(const char *s) {
    while (*s != '\0') {
        if (*s != ' ' && *s != '\t') {
            return 0;
        }
        s++;
    }
    return 1;
}

static int split_csv_line(char *line, char *fields[], int max_fields) {
    int count = 0;
    char *p = line;

    for (;;) {
        if (count < max_fields) {
            fields[count] = p;
        }
        count++;

        char *comma = strchr(p, ',');
        if (comma == NULL) {
            break;
        }
        *comma = '\0';
        p = comma + 1;
    }
    return count;
}

static int parse_int_strict(const char *s, int *out) {
    if (s == NULL || *s == '\0') {
        return -1;
    }
    if (isspace((unsigned char)s[0])) {
        return -1;
    }
    errno = 0;
    char *end = NULL;
    long val = strtol(s, &end, 10);
    if (end == s || *end != '\0' || errno == ERANGE) {
        return -1;
    }
    if (val < INT_MIN || val > INT_MAX) {
        return -1;
    }
    *out = (int)val;
    return 0;
}

static int compare_jobs_arrival_id(const void *a, const void *b) {
    const job_t *ja = (const job_t *)a;
    const job_t *jb = (const job_t *)b;

    if (ja->arrival_time != jb->arrival_time) {
        return (ja->arrival_time < jb->arrival_time) ? -1 : 1;
    }
    if (ja->job_id != jb->job_id) {
        return (ja->job_id < jb->job_id) ? -1 : 1;
    }
    return 0;
}

int load_jobs(const char *path, job_t *jobs, int max_jobs) {
    if (path == NULL || jobs == NULL || max_jobs <= 0) {
        fprintf(stderr, "Error: invalid arguments to load_jobs\n");
        return -1;
    }

    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error: cannot open '%s': %s\n", path, strerror(errno));
        return -1;
    }

    int limit = (max_jobs < MAX_JOBS) ? max_jobs : MAX_JOBS;
    char buf[CSV_LINE_BUF];
    int line_no = 0;
    int has_header = 0;
    int count = 0;

    while (fgets(buf, (int)sizeof(buf), fp) != NULL) {
        line_no++;
        size_t len = strlen(buf);

        if (len == sizeof(buf) - 1 && buf[len - 1] != '\n') {
            int next_ch = fgetc(fp);
            if (next_ch != EOF && next_ch != '\n') {
                fprintf(stderr, "Error: %s:%d: line exceeds maximum length (%d bytes)\n",
                        path, line_no, CSV_LINE_BUF - 1);
                fclose(fp);
                return -1;
            }
        }

        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
            buf[--len] = '\0';
        }

        char *line = buf;
        if (line_no == 1 && len >= 3 &&
            (unsigned char)line[0] == 0xEF &&
            (unsigned char)line[1] == 0xBB &&
            (unsigned char)line[2] == 0xBF) {
            line += 3;
        }

        if (is_blank_line(line)) {
            continue;
        }

        char *fields[CSV_NUM_COLS];
        int n_cols = split_csv_line(line, fields, CSV_NUM_COLS);

        if (!has_header) {
            if (n_cols != CSV_NUM_COLS) {
                fprintf(stderr, "Error: %s:%d: invalid header (expected %d columns, got %d)\n",
                        path, line_no, CSV_NUM_COLS, n_cols);
                fclose(fp);
                return -1;
            }
            for (int i = 0; i < CSV_NUM_COLS; i++) {
                fields[i] = trim_whitespace(fields[i]);
                if (strcmp(fields[i], EXPECTED_HEADER[i]) != 0) {
                    fprintf(stderr,
                            "Error: %s:%d: missing or invalid CSV header "
                            "(expected 'job_id,seller_id,arrival_time,estimated_runtime,priority,job_type')\n",
                            path, line_no);
                    fclose(fp);
                    return -1;
                }
            }
            has_header = 1;
            continue;
        }

        if (n_cols != CSV_NUM_COLS) {
            fprintf(stderr, "Error: %s:%d: expected %d columns, got %d\n",
                    path, line_no, CSV_NUM_COLS, n_cols);
            fclose(fp);
            return -1;
        }

        for (int i = 0; i < CSV_NUM_COLS; i++) {
            fields[i] = trim_whitespace(fields[i]);
        }

        if (count >= limit) {
            fprintf(stderr, "Error: %s:%d: too many jobs (maximum is %d)\n",
                    path, line_no, limit);
            fclose(fp);
            return -1;
        }

        int job_id = 0;
        int arrival_time = 0;
        int estimated_runtime = 0;
        int priority = 0;

        if (parse_int_strict(fields[0], &job_id) != 0) {
            fprintf(stderr, "Error: %s:%d: invalid job_id '%s'\n",
                    path, line_no, fields[0]);
            fclose(fp);
            return -1;
        }
        if (parse_int_strict(fields[2], &arrival_time) != 0) {
            fprintf(stderr, "Error: %s:%d: invalid arrival_time '%s'\n",
                    path, line_no, fields[2]);
            fclose(fp);
            return -1;
        }
        if (parse_int_strict(fields[3], &estimated_runtime) != 0) {
            fprintf(stderr, "Error: %s:%d: invalid estimated_runtime '%s'\n",
                    path, line_no, fields[3]);
            fclose(fp);
            return -1;
        }
        if (parse_int_strict(fields[4], &priority) != 0) {
            fprintf(stderr, "Error: %s:%d: invalid priority '%s'\n",
                    path, line_no, fields[4]);
            fclose(fp);
            return -1;
        }

        if (arrival_time < 0) {
            fprintf(stderr, "Error: %s:%d: arrival_time must be >= 0 (got %d)\n",
                    path, line_no, arrival_time);
            fclose(fp);
            return -1;
        }
        if (estimated_runtime < 1) {
            fprintf(stderr, "Error: %s:%d: estimated_runtime must be >= 1 (got %d)\n",
                    path, line_no, estimated_runtime);
            fclose(fp);
            return -1;
        }
        if (priority < 0) {
            fprintf(stderr, "Error: %s:%d: priority must be >= 0 (got %d)\n",
                    path, line_no, priority);
            fclose(fp);
            return -1;
        }

        size_t seller_len = strlen(fields[1]);
        if (seller_len == 0) {
            fprintf(stderr, "Error: %s:%d: seller_id cannot be empty\n",
                    path, line_no);
            fclose(fp);
            return -1;
        }
        if (seller_len >= sizeof(jobs[count].seller_id)) {
            fprintf(stderr, "Error: %s:%d: seller_id too long (%zu >= %zu)\n",
                    path, line_no, seller_len, sizeof(jobs[count].seller_id));
            fclose(fp);
            return -1;
        }

        size_t type_len = strlen(fields[5]);
        if (type_len == 0) {
            fprintf(stderr, "Error: %s:%d: job_type cannot be empty\n",
                    path, line_no);
            fclose(fp);
            return -1;
        }
        if (type_len >= sizeof(jobs[count].job_type)) {
            fprintf(stderr, "Error: %s:%d: job_type too long (%zu >= %zu)\n",
                    path, line_no, type_len, sizeof(jobs[count].job_type));
            fclose(fp);
            return -1;
        }

        for (int i = 0; i < count; i++) {
            if (jobs[i].job_id == job_id) {
                fprintf(stderr, "Error: %s:%d: duplicate job_id %d\n",
                        path, line_no, job_id);
                fclose(fp);
                return -1;
            }
        }

        job_t *job = &jobs[count];
        memset(job, 0, sizeof(*job));
        job->job_id = job_id;
        memcpy(job->seller_id, fields[1], seller_len + 1);
        job->arrival_time = arrival_time;
        job->estimated_runtime = estimated_runtime;
        job->priority = priority;
        memcpy(job->job_type, fields[5], type_len + 1);
        job->start_time = -1;
        job->finish_time = -1;
        job->status = JOB_WAITING;
        job->worker_id = -1;
        count++;
    }

    if (ferror(fp)) {
        fprintf(stderr, "Error: read failure on '%s'\n", path);
        fclose(fp);
        return -1;
    }

    fclose(fp);

    if (!has_header) {
        fprintf(stderr, "Error: %s: missing CSV header\n", path);
        return -1;
    }
    if (count == 0) {
        fprintf(stderr, "Error: %s: CSV contains no jobs\n", path);
        return -1;
    }

    qsort(jobs, (size_t)count, sizeof(job_t), compare_jobs_arrival_id);
    return count;
}

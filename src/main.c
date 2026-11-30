#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "common.h"

/* Large arrays kept off the stack. */
static job_t jobs[MAX_JOBS];
static worker_t workers[MAX_WORKERS];

int
main (int argc, char **argv)
{
  policy_t policy;
  char *end;
  long n_workers;
  int n;

  if (argc != 4)
    {
      fprintf (stderr,
               "usage: ./scheduler <jobs.csv> <fifo|sjf|priority|aging> <workers>\n");
      return 1;
    }

  if (parse_policy (argv[2], &policy) != 0)
    {
      fprintf (stderr, "error: unknown policy '%s' (fifo|sjf|priority|aging)\n",
               argv[2]);
      return 1;
    }

  errno = 0;
  n_workers = strtol (argv[3], &end, 10);
  if (errno != 0 || end == argv[3] || *end != '\0'
      || n_workers < 1 || n_workers > MAX_WORKERS)
    {
      fprintf (stderr, "error: workers must be an integer in 1..%d, got '%s'\n",
               MAX_WORKERS, argv[3]);
      return 1;
    }

  n = load_jobs (argv[1], jobs, MAX_JOBS);
  if (n < 0)
    return 1;                   /* the parser already printed the error */

  run_simulation (jobs, n, policy, (int) n_workers, workers);
  print_summary (argv[1], policy, jobs, n, workers, (int) n_workers);
  return 0;
}
#define _POSIX_C_SOURCE 200809L   /* clock_gettime, nanosleep */

#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "common.h"

/* Shared state.  Everything below is protected by queue_mutex, except t0,
   which is written once before any worker thread exists. */
static pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t job_available = PTHREAD_COND_INITIALIZER;

static struct timespec t0;
static job_t *jobs;             /* sorted by (arrival_time, job_id) by the parser */
static int n_jobs;
static int next_arrival;        /* first job not yet admitted to the ready queue */
static policy_t policy;

/* ---- Clock (section 2.4, point 1) ---- */

static long long
elapsed_us (void)
{
  struct timespec now;

  clock_gettime (CLOCK_MONOTONIC, &now);
  return (long long) (now.tv_sec - t0.tv_sec) * 1000000LL
         + (now.tv_nsec - t0.tv_nsec) / 1000;
}

/* Elapsed ticks since t0, rounded to the nearest tick. */
int
sim_now (void)
{
  return (int) ((elapsed_us () + TIME_UNIT_US / 2) / TIME_UNIT_US);
}

/* Sleep until the absolute time t0 + tick units.  Looping also covers a
   sleep cut short by a signal (EINTR).  Absolute targets keep delays from
   adding up, unlike usleep(runtime * TIME_UNIT_US) (section 2.4, point 2). */
void
sleep_until_tick (int tick)
{
  for (;;)
    {
      long long left = (long long) tick * TIME_UNIT_US - elapsed_us ();
      struct timespec ts;

      if (left <= 0)
        return;
      ts.tv_sec = left / 1000000LL;
      ts.tv_nsec = (left % 1000000LL) * 1000;
      nanosleep (&ts, NULL);
    }
}

/* ---- Called with queue_mutex held ---- */

/* Admit every job with arrival_time <= now, in (arrival_time, job_id) order,
   each exactly once. */
static void
admit_arrivals (int now)
{
  while (next_arrival < n_jobs && jobs[next_arrival].arrival_time <= now)
    ready_queue_push (&jobs[next_arrival++]);
}

/* Dispatcher: activate the job chosen by the scheduler on this worker. */
void
dispatcher_assign_job (worker_t *worker, job_t *job, int now)
{
  job->status = JOB_RUNNING;
  job->start_time = now;
  job->finish_time = now + job->estimated_runtime;
  job->worker_id = worker->worker_id;
  printf ("[time=%d] Worker %d starts Job %d seller=%s runtime=%d priority=%d\n",
          now, worker->worker_id, job->job_id, job->seller_id,
          job->estimated_runtime, job->priority);
}

/* ---- Worker thread (section 2.4, point 5) ---- */

void *
worker_loop (void *arg)
{
  worker_t *self = arg;
  int now = 0;

  pthread_mutex_lock (&queue_mutex);
  for (;;)
    {
      job_t *job;

      admit_arrivals (now);
      /* while, not if: a woken worker may still find the queue empty. */
      while (ready_queue_size () == 0)
        {
          if (next_arrival == n_jobs)
            {
              pthread_mutex_unlock (&queue_mutex);
              return NULL;      /* nothing queued, nothing left to arrive */
            }
          pthread_cond_wait (&job_available, &queue_mutex);
          now = sim_now ();     /* woken by the submitter at a tick boundary */
          admit_arrivals (now);
        }

      job = scheduler_get_next_job (policy, now);   /* scheduler decides */
      dispatcher_assign_job (self, job, now);       /* dispatcher activates */
      pthread_mutex_unlock (&queue_mutex);

      sleep_until_tick (job->finish_time);          /* "run" the job, lock NOT held */

      pthread_mutex_lock (&queue_mutex);
      now = job->finish_time;                       /* logical time, no clock read */
      job->status = JOB_DONE;
      self->busy_time += job->estimated_runtime;
      printf ("[time=%d] Worker %d finishes Job %d\n",
              job->finish_time, self->worker_id, job->job_id);
    }
}

/* ---- Submitter, on the main thread (section 2.4, point 4) ---- */

void
run_simulation (job_t *job_list, int n, policy_t pol, int n_workers,
                worker_t *workers)
{
  int i, rc, created;

  jobs = job_list;
  n_jobs = n;
  next_arrival = 0;
  policy = pol;
  for (i = 0; i < n_workers; i++)
    {
      workers[i].worker_id = i;
      workers[i].busy_time = 0;
    }

  clock_gettime (CLOCK_MONOTONIC, &t0);           /* before any thread exists */

  created = 0;
  for (i = 0; i < n_workers; i++)
    {
      rc = pthread_create (&workers[i].thread, NULL, worker_loop, &workers[i]);
      if (rc != 0)
        {
          fprintf (stderr, "pthread_create worker %d: %s\n", i, strerror (rc));
          break;
        }
      created++;
    }

  /* Release jobs at each distinct arrival time, in increasing order. */
  i = 0;
  while (i < n)
    {
      int arrival = jobs[i].arrival_time;

      sleep_until_tick (arrival);
      pthread_mutex_lock (&queue_mutex);
      admit_arrivals (arrival);
      pthread_cond_broadcast (&job_available);
      pthread_mutex_unlock (&queue_mutex);
      while (i < n && jobs[i].arrival_time == arrival)
        i++;
    }

  /* Everything released: wake idle workers so they see there is nothing left. */
  pthread_mutex_lock (&queue_mutex);
  pthread_cond_broadcast (&job_available);
  pthread_mutex_unlock (&queue_mutex);

  for (i = 0; i < created; i++)
    {
      rc = pthread_join (workers[i].thread, NULL);
      if (rc != 0)
        fprintf (stderr, "pthread_join worker %d: %s\n", i, strerror (rc));
    }
}
#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <stdio.h>

// Thread pool job: scan a single port on a host.
typedef struct
{
    const char *host;
    int port;
    int timeout_ms;
    int verbose;
    FILE *report;
} scan_job_t;

// Opaque thread pool handle.
typedef struct threadpool *threadpool_t;

// Create a thread pool with num_workers threads.
// Returns NULL on error.
threadpool_t threadpool_create(int num_workers);

// Queue a scan job. Returns 0 on success, -1 on error.
int threadpool_queue_job(threadpool_t pool, scan_job_t job);

// Wait for all queued jobs to complete.
// Returns the count of open ports found across all jobs.
int threadpool_wait_all(threadpool_t pool);

// Destroy the thread pool and free resources.
void threadpool_destroy(threadpool_t pool);

#endif // THREADPOOL_H

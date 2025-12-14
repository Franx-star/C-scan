#define _POSIX_C_SOURCE 200112L
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include "../include/threadpool.h"
#include "../include/scanner.h"
#include "../include/utils.h"

#define MAX_QUEUE_SIZE 10000

typedef struct
{
    scan_job_t job;
    int valid; // 1 if this slot has a job
} queue_item_t;

struct threadpool
{
    pthread_t *workers;
    int num_workers;
    queue_item_t *queue;
    int queue_head, queue_tail;
    int queue_size;
    pthread_mutex_t lock;
    pthread_cond_t cond;
    int shutdown;
    int open_count; // total open ports found
};

static void *worker_thread(void *arg)
{
    threadpool_t pool = (threadpool_t)arg;
    while (1)
    {
        pthread_mutex_lock(&pool->lock);
        // Wait for work
        while (pool->queue_size == 0 && !pool->shutdown)
        {
            pthread_cond_wait(&pool->cond, &pool->lock);
        }
        if (pool->shutdown && pool->queue_size == 0)
        {
            pthread_mutex_unlock(&pool->lock);
            break;
        }
        // Dequeue job
        if (pool->queue_size == 0)
        {
            pthread_mutex_unlock(&pool->lock);
            continue;
        }
        queue_item_t item = pool->queue[pool->queue_head];
        pool->queue_head = (pool->queue_head + 1) % MAX_QUEUE_SIZE;
        pool->queue_size--;
        pthread_mutex_unlock(&pool->lock);

        // Execute job (outside lock)
        if (item.valid)
        {
            scan_job_t job = item.job;
            int ok = scan_port(job.host, job.port, job.timeout_ms);
            if (ok)
            {
                char svc[64];
                port_service_name(job.port, svc, sizeof(svc));
                printf("Port %d OPEN (%s)\n", job.port, svc);
                if (job.report)
                    fprintf(job.report, "Port %d OPEN (%s)\n", job.port, svc);
                pthread_mutex_lock(&pool->lock);
                pool->open_count++;
                pthread_mutex_unlock(&pool->lock);
            }
            else if (job.verbose)
            {
                char svc[64];
                port_service_name(job.port, svc, sizeof(svc));
                printf("Port %d CLOSED (%s)\n", job.port, svc);
                if (job.report)
                    fprintf(job.report, "Port %d CLOSED (%s)\n", job.port, svc);
            }
        }
    }
    return NULL;
}

threadpool_t threadpool_create(int num_workers)
{
    if (num_workers <= 0)
        num_workers = 1;
    if (num_workers > 256)
        num_workers = 256; // cap
    threadpool_t pool = malloc(sizeof(struct threadpool));
    if (!pool)
        return NULL;
    pool->num_workers = num_workers;
    pool->queue = malloc(MAX_QUEUE_SIZE * sizeof(queue_item_t));
    pool->workers = malloc(num_workers * sizeof(pthread_t));
    if (!pool->queue || !pool->workers)
    {
        free(pool->queue);
        free(pool->workers);
        free(pool);
        return NULL;
    }
    pool->queue_head = 0;
    pool->queue_tail = 0;
    pool->queue_size = 0;
    pool->shutdown = 0;
    pool->open_count = 0;
    pthread_mutex_init(&pool->lock, NULL);
    pthread_cond_init(&pool->cond, NULL);
    // Spawn workers
    for (int i = 0; i < num_workers; i++)
    {
        if (pthread_create(&pool->workers[i], NULL, worker_thread, pool) != 0)
        {
            // Error creating thread; clean up and return NULL
            pool->shutdown = 1;
            pthread_cond_broadcast(&pool->cond);
            for (int j = 0; j < i; j++)
            {
                pthread_join(pool->workers[j], NULL);
            }
            pthread_mutex_destroy(&pool->lock);
            pthread_cond_destroy(&pool->cond);
            free(pool->queue);
            free(pool->workers);
            free(pool);
            return NULL;
        }
    }
    return pool;
}

int threadpool_queue_job(threadpool_t pool, scan_job_t job)
{
    pthread_mutex_lock(&pool->lock);
    if (pool->queue_size >= MAX_QUEUE_SIZE)
    {
        pthread_mutex_unlock(&pool->lock);
        return -1; // queue full
    }
    queue_item_t item = {.job = job, .valid = 1};
    pool->queue[pool->queue_tail] = item;
    pool->queue_tail = (pool->queue_tail + 1) % MAX_QUEUE_SIZE;
    pool->queue_size++;
    pthread_cond_signal(&pool->cond);
    pthread_mutex_unlock(&pool->lock);
    return 0;
}

int threadpool_wait_all(threadpool_t pool)
{
    pthread_mutex_lock(&pool->lock);
    // Wait for queue to drain
    while (pool->queue_size > 0)
    {
        pthread_cond_wait(&pool->cond, &pool->lock);
    }
    int result = pool->open_count;
    pthread_mutex_unlock(&pool->lock);
    return result;
}

void threadpool_destroy(threadpool_t pool)
{
    if (!pool)
        return;
    pthread_mutex_lock(&pool->lock);
    pool->shutdown = 1;
    pthread_cond_broadcast(&pool->cond);
    pthread_mutex_unlock(&pool->lock);
    for (int i = 0; i < pool->num_workers; i++)
    {
        pthread_join(pool->workers[i], NULL);
    }
    pthread_mutex_destroy(&pool->lock);
    pthread_cond_destroy(&pool->cond);
    free(pool->queue);
    free(pool->workers);
    free(pool);
}

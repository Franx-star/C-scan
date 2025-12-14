/*
 * main.c
 * TCP Port Scanner with optional concurrency
 * Usage: c-scan <host> <start-port> <end-port> <timeout_ms> [-v] [-c <workers>]
 */

#define _POSIX_C_SOURCE 200112L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../include/scanner.h"
#include "../include/utils.h"

int main(int argc, char **argv)
{
    if (argc < 5)
    {
        fprintf(stderr, "Usage: %s <host> <start-port> <end-port> <timeout_ms>\n", argv[0]);
        fprintf(stderr, "Example: %s localhost 80 443 3000\n", argv[0]);
        return 1;
    }

    const char *host = argv[1];
    int start_port = atoi(argv[2]);
    int end_port = atoi(argv[3]);
    int timeout_ms = atoi(argv[4]);
    int num_workers = 1; // default to single-threaded (sequential)

    if (start_port <= 0 || end_port <= 0 || timeout_ms <= 0)
    {
        fprintf(stderr, "Ports and timeout must be positive integers.\n");
        return 2;
    }

    if (start_port > end_port)
    {
        fprintf(stderr, "start-port must be <= end-port.\n");
        return 2;
    }

    int verbose = 0;
    // Parse optional flags: -v/--verbose, -c <concurrency>
    for (int i = 5; i < argc; i++)
    {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0)
        {
            verbose = 1;
        }
        else if (strcmp(argv[i], "-c") == 0 && i + 1 < argc)
        {
            num_workers = atoi(argv[++i]);
            if (num_workers <= 0)
                num_workers = 1;
        }
    }

    printf("Scanning %s ports %d-%d with %d ms timeout...\n", host, start_port, end_port, timeout_ms);

    // Open timestamped report file (optional). If opening fails, continue without file.
    FILE *report = NULL;
    report = open_timestamped_report();
    if (report)
    {
        fprintf(report, "Scanning %s ports %d-%d with %d ms timeout (%d worker(s))...\n\n", host, start_port, end_port, timeout_ms, num_workers);
    }

    // Measure elapsed time
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    int open_count = (num_workers > 1)
                         ? scan_range_concurrent(host, start_port, end_port, timeout_ms, verbose, report, num_workers)
                         : scan_range(host, start_port, end_port, timeout_ms, verbose, report);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;

    if (report)
    {
        fprintf(report, "\nScan complete: %d port(s) open.\n", open_count);
        fprintf(report, "Elapsed time: %.3f s\n", elapsed);
        close_report(report);
        printf("\nReport saved to 'reports/' directory.\n");
    }

    printf("\nScan complete: %d port(s) open.\n", open_count);
    printf("Elapsed time: %.3f s\n", elapsed);
    return 0;
}

 
#define _POSIX_C_SOURCE 200112L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>

#include "../include/scanner.h"
#include "../include/utils.h"

// Non-blocking connect with timeout. Returns true if connected.
bool scan_port(const char *host, int port, int timeout_ms)
{
    struct addrinfo hints, *res = NULL, *rp;
    char portstr[6];
    int sfd = -1;
    int ret = 0;

    snprintf(portstr, sizeof(portstr), "%d", port);
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(host, portstr, &hints, &res) != 0)
    {
        return false;
    }

    for (rp = res; rp != NULL; rp = rp->ai_next)
    {
        sfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sfd == -1)
            continue;

        // Set non-blocking
        int flags = fcntl(sfd, F_GETFL, 0);
        if (flags == -1)
            flags = 0;
        fcntl(sfd, F_SETFL, flags | O_NONBLOCK);

        int c = connect(sfd, rp->ai_addr, rp->ai_addrlen);
        if (c == 0)
        {
            // immediate connect
            ret = 1;
            close(sfd);
            break;
        }
        else if (errno == EINPROGRESS)
        {
            // wait for writable or timeout
            fd_set wfds;
            FD_ZERO(&wfds);
            FD_SET(sfd, &wfds);
            struct timeval tv;
            tv.tv_sec = timeout_ms / 1000;
            tv.tv_usec = (timeout_ms % 1000) * 1000;
            int sel = select(sfd + 1, NULL, &wfds, NULL, &tv);
            if (sel > 0 && FD_ISSET(sfd, &wfds))
            {
                // check for socket error
                int so_err = 0;
                socklen_t len = sizeof(so_err);
                getsockopt(sfd, SOL_SOCKET, SO_ERROR, &so_err, &len);
                if (so_err == 0)
                {
                    ret = 1;
                }
            }
            close(sfd);
            if (ret)
                break;
        }
        else
        {
            close(sfd);
            continue;
        }
    }

    freeaddrinfo(res);
    return ret == 1;
}

// Scan a range of ports. Returns count of open ports.
int scan_range(const char *host, int start_port, int end_port, int timeout_ms, int verbose, FILE *report)
{
    int open_count = 0;
    for (int port = start_port; port <= end_port; port++)
    {
        int ok = scan_port(host, port, timeout_ms);
        char svc[64];
        port_service_name(port, svc, sizeof(svc));
        if (ok)
        {
            printf("Port %d OPEN (%s)\n", port, svc);
            if (report)
                fprintf(report, "Port %d OPEN (%s)\n", port, svc);
            open_count++;
        }
        else if (verbose)
        {
            printf("Port %d CLOSED (%s)\n", port, svc);
            if (report)
                fprintf(report, "Port %d CLOSED (%s)\n", port, svc);
        }
    }
    return open_count;
}

#include "../include/threadpool.h"

// Concurrent scan using thread pool.
int scan_range_concurrent(const char *host, int start_port, int end_port, int timeout_ms, int verbose, FILE *report, int num_workers)
{
    threadpool_t pool = threadpool_create(num_workers);
    if (!pool)
    {
        // Fall back to sequential scan
        return scan_range(host, start_port, end_port, timeout_ms, verbose, report);
    }

    // Queue all ports
    for (int port = start_port; port <= end_port; port++)
    {
        scan_job_t job = {
            .host = host,
            .port = port,
            .timeout_ms = timeout_ms,
            .verbose = verbose,
            .report = report};
        if (threadpool_queue_job(pool, job) != 0)
        {
            // Queue full; wait for workers to complete and requeue
            threadpool_wait_all(pool);
            // Requeue this job
            threadpool_queue_job(pool, job);
        }
    }

    // Wait for all jobs to complete
    int open_count = threadpool_wait_all(pool);
    threadpool_destroy(pool);
    return open_count;
}

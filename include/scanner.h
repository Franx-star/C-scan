#ifndef SCANNER_H
#define SCANNER_H

#include <stdbool.h>
#include <stdio.h>

// Attempts to connect to host:port with a timeout in milliseconds.
// Returns true if the connection succeeded (port open), false otherwise.
bool scan_port(const char *host, int port, int timeout_ms);

// Scan a range of ports on a host. Prints results to stdout.
// If verbose is non-zero, prints closed ports as well.
// Returns the count of open ports found.
// scan_range: last parameter 'report' may be NULL; if non-NULL results are appended to the file.
int scan_range(const char *host, int start_port, int end_port, int timeout_ms, int verbose, FILE *report);

// Concurrent scan: uses a thread pool with num_workers threads.
// Returns count of open ports found.
int scan_range_concurrent(const char *host, int start_port, int end_port, int timeout_ms, int verbose, FILE *report, int num_workers);

#endif // SCANNER_H

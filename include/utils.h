#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>

// Create reports/ if needed and open a timestamped report file for writing.
// Returns a FILE* or NULL on error.
FILE *open_timestamped_report(void);

// Close the report file.
void close_report(FILE *f);

// Resolve common service name for a TCP port. Writes the name into buf (buflen)
// and returns buf. If no service found, writes "unknown".
char *port_service_name(int port, char *buf, size_t buflen);

#endif // UTILS_H

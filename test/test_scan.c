#include <stdio.h>
#include "../include/scanner.h"

int main(void)
{
    const char *host = "127.0.0.1";
    int port = 80; // common service (may be closed on some machines)
    int timeout_ms = 500;

    printf("Running basic test: scan_port(%s,%d) with %d ms timeout...\n", host, port, timeout_ms);
    int ok = scan_port(host, port, timeout_ms);
    printf("Result: %s\n", ok ? "OPEN" : "CLOSED or TIMED OUT");

    // Always exit 0 to avoid CI failure on machines with no services; this is a smoke test.
    return 0;
}

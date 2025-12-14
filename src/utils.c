#include <stdio.h>
#include <time.h>
#include <sys/stat.h>
#include <errno.h>
#include "../include/utils.h"
#include <netdb.h>
#include <arpa/inet.h>

// Create 'reports' directory (if it doesn't exist) and open a timestamped file.
FILE *open_timestamped_report(void)
{
    const char *dir = "reports";
    if (mkdir(dir, 0755) != 0)
    {
        if (errno != EEXIST)
        {
            return NULL;
        }
    }

    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    if (!tm)
        return NULL;

    char fname[256];
    snprintf(fname, sizeof(fname), "%s/scan_%04d%02d%02d_%02d%02d%02d.txt",
             dir, tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday,
             tm->tm_hour, tm->tm_min, tm->tm_sec);

    FILE *f = fopen(fname, "w");
    if (!f)
        return NULL;
    fprintf(f, "Scan report generated: %04d-%02d-%02d %02d:%02d:%02d\n",
            tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday,
            tm->tm_hour, tm->tm_min, tm->tm_sec);
    fprintf(f, "\n");
    return f;
}

void close_report(FILE *f)
{
    if (f)
        fclose(f);
}

// Resolve common service name for a TCP port. Writes the name into buf (buflen)
// and returns buf. If no service found, writes "unknown".
char *port_service_name(int port, char *buf, size_t buflen)
{
    if (!buf || buflen == 0)
        return NULL;
    struct servent *se = getservbyport(htons(port), "tcp");
    if (se && se->s_name)
    {
        snprintf(buf, buflen, "%s", se->s_name);
    }
    else
    {
        snprintf(buf, buflen, "unknown");
    }
    return buf;
}

/* fb_http.c -- Minimal HTTP GET for Freiberg
 *
 * Uses curl CLI because writing an HTTP client from scratch
 * in C for a market terminal is a waste of everyone's time.
 * Curl is everywhere. If your system doesn't have curl,
 * you have bigger problems than stock prices.
 *
 * (c) 2026 Zane Hambly. Apache 2.0.
 */

#include "freiberg.h"

/* Shell out to curl. Not elegant. Very reliable.
 * Returns bytes read, or -1 on failure. */

int
fb_http_get(const char *url, char *buf, int bufsz)
{
    char cmd[1024];
    FILE *fp;
    int n;

    snprintf(cmd, sizeof(cmd),
             "curl -sL -m 10 -H \"User-Agent: Mozilla/5.0\" \"%s\" 2>/dev/null",
             url);

    fp = popen(cmd, "r");
    if (!fp) return -1;

    n = (int)fread(buf, 1, (size_t)(bufsz - 1), fp);
    pclose(fp);

    if (n <= 0) return -1;
    buf[n] = '\0';
    return n;
}

uint64_t
fb_now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (uint64_t)ts.tv_sec * 1000 + (uint64_t)ts.tv_nsec / 1000000;
}

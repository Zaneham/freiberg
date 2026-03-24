/* fb_util.c -- Utility functions for Freiberg
 *
 * Number formatting, sparklines, time helpers. The boring
 * stuff that makes the terminal output look not-terrible.
 *
 * (c) 2026 Zane Hambly. Apache 2.0.
 */

#include "freiberg.h"
#include <math.h>

/* ---- Format number with commas ----
 * 70832.52 → "70,832.52"
 * Writes into buf, returns buf. */

char *
fb_fmtnum(double val, int decimals, char *buf, int bufsz)
{
    char raw[64];
    char *dot;
    int ilen, commas, total, i, j;

    snprintf(raw, sizeof(raw), "%.*f", decimals, val);

    dot = strchr(raw, '.');
    ilen = dot ? (int)(dot - raw) : (int)strlen(raw);

    /* Count leading minus */
    {
        int start = (raw[0] == '-') ? 1 : 0;
        int digits = ilen - start;
        commas = (digits - 1) / 3;
    }

    total = ilen + commas + (dot ? (int)strlen(dot) : 0);
    if (total >= bufsz) {
        strncpy(buf, raw, (size_t)(bufsz - 1));
        buf[bufsz - 1] = '\0';
        return buf;
    }

    /* Copy with commas */
    j = 0;
    {
        int start = (raw[0] == '-') ? 1 : 0;
        int digits = ilen - start;
        int pos = 0;

        if (raw[0] == '-') buf[j++] = '-';

        for (i = start; i < ilen; i++) {
            buf[j++] = raw[i];
            pos++;
            if (pos < digits && (digits - pos) % 3 == 0)
                buf[j++] = ',';
        }
    }

    /* Copy decimal part */
    if (dot) {
        int k;
        for (k = 0; dot[k]; k++)
            buf[j++] = dot[k];
    }

    buf[j] = '\0';
    return buf;
}

/* ---- Sparkline from price history ----
 * Takes an array of values, renders as Unicode block chars.
 * ▁▂▃▄▅▆▇█ (U+2581 through U+2588) */

static const char *spark_chars[] = {
    "\xe2\x96\x81", "\xe2\x96\x82", "\xe2\x96\x83",
    "\xe2\x96\x84", "\xe2\x96\x85", "\xe2\x96\x86",
    "\xe2\x96\x87", "\xe2\x96\x88"
};

char *
fb_spark(const double *vals, int n, char *buf, int bufsz)
{
    double mn = 1e30, mx = -1e30;
    double range;
    int i, pos = 0;

    if (n <= 0 || bufsz < 4) { buf[0] = '\0'; return buf; }

    for (i = 0; i < n; i++) {
        if (vals[i] < mn) mn = vals[i];
        if (vals[i] > mx) mx = vals[i];
    }

    range = mx - mn;
    if (range < 0.0001) range = 1.0;

    for (i = 0; i < n && pos + 4 < bufsz; i++) {
        int level = (int)((vals[i] - mn) / range * 7.0);
        if (level < 0) level = 0;
        if (level > 7) level = 7;
        {
            const char *ch = spark_chars[level];
            int k;
            for (k = 0; ch[k] && pos + 1 < bufsz; k++)
                buf[pos++] = ch[k];
        }
    }

    buf[pos] = '\0';
    return buf;
}

/* ---- Market status ----
 * Checks if US markets are open based on current UTC time.
 * NYSE/NASDAQ: 9:30-16:00 ET, Mon-Fri.
 * Returns 0=closed, 1=pre-market, 2=open, 3=after-hours */

int
fb_mkt_status(void)
{
    time_t now = time(NULL);
    struct tm *utc = gmtime(&now);
    int hour_et, min_et, dow;

    if (!utc) return 0;

    /* UTC to ET (roughly — ignores DST transitions) */
    hour_et = (utc->tm_hour - 4 + 24) % 24;
    min_et = utc->tm_min;
    dow = utc->tm_wday; /* 0=Sun, 6=Sat */

    /* Weekend */
    if (dow == 0 || dow == 6) return 0;

    /* Pre-market: 4:00 - 9:30 ET */
    if (hour_et >= 4 && (hour_et < 9 || (hour_et == 9 && min_et < 30)))
        return 1;

    /* Market open: 9:30 - 16:00 ET */
    if ((hour_et == 9 && min_et >= 30) || (hour_et >= 10 && hour_et < 16))
        return 2;

    /* After hours: 16:00 - 20:00 ET */
    if (hour_et >= 16 && hour_et < 20)
        return 3;

    return 0;
}

/* ---- Format market status string ---- */

const char *
fb_mkt_str(int status)
{
    switch (status) {
    case 0: return "CLOSED";
    case 1: return "PRE-MARKET";
    case 2: return "OPEN";
    case 3: return "AFTER-HOURS";
    default: return "UNKNOWN";
    }
}

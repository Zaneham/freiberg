/* fb_yahoo.c -- Yahoo Finance data source
 *
 * Uses the v8 finance API. No key needed. Unofficial but
 * stable enough that half the internet relies on it.
 * If Yahoo kills it we fall through to the next source.
 *
 * (c) 2026 Zane Hambly. Apache 2.0.
 */

#include "freiberg.h"

/* Ghetto JSON parser. We don't need a full parser — just
 * find "key":value pairs in the response. Yahoo's API
 * returns predictable JSON so this works fine. If it
 * breaks, the quote comes back with valid=0 and we
 * try the next source. */

static double
jval(const char *json, const char *key)
{
    char pat[64];
    const char *p;
    int klen;

    klen = snprintf(pat, sizeof(pat), "\"%s\":", key);
    if (klen <= 0) return 0.0;

    p = strstr(json, pat);
    if (!p) return 0.0;
    p += klen;

    /* skip whitespace */
    while (*p == ' ' || *p == '\t') p++;

    return atof(p);
}

static const char *
jstr(const char *json, const char *key, char *out, int max)
{
    char pat[64];
    const char *p, *end;
    int klen, slen;

    klen = snprintf(pat, sizeof(pat), "\"%s\":\"", key);
    if (klen <= 0) return NULL;

    p = strstr(json, pat);
    if (!p) return NULL;
    p += klen;

    end = strchr(p, '"');
    if (!end) return NULL;

    slen = (int)(end - p);
    if (slen >= max) slen = max - 1;
    memcpy(out, p, (size_t)slen);
    out[slen] = '\0';
    return out;
}

int
fb_yahoo(const char *sym, fb_quote_t *out)
{
    char url[256];
    char buf[FB_BUF_SZ];
    int n;
    const char *result;

    snprintf(url, sizeof(url),
             "https://query1.finance.yahoo.com/v8/finance/chart/%s"
             "?interval=1d&range=1d", sym);

    n = fb_http_get(url, buf, FB_BUF_SZ);
    if (n <= 0) return -1;

    /* Check for error */
    if (strstr(buf, "\"error\"") && !strstr(buf, "\"error\":null"))
        return -1;

    /* Find the meta section for price info */
    result = strstr(buf, "\"meta\"");
    if (!result) return -1;

    memset(out, 0, sizeof(*out));
    strncpy(out->sym, sym, FB_SYM_LEN - 1);

    out->price      = jval(result, "regularMarketPrice");
    out->prev_close = jval(result, "chartPreviousClose");
    out->high       = jval(result, "regularMarketDayHigh");
    out->low        = jval(result, "regularMarketDayLow");
    out->volume     = jval(result, "regularMarketVolume");

    jstr(result, "shortName", out->name, FB_NAME_LEN);

    if (out->price <= 0.0) return -1;

    /* Compute change */
    if (out->prev_close > 0.0) {
        out->change = out->price - out->prev_close;
        out->pct = (out->change / out->prev_close) * 100.0;
    }

    out->ts = fb_now_ms();
    out->quality = FB_Q_DELAYED;
    out->valid = 1;

    return 0;
}

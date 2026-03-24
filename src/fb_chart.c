/* fb_chart.c -- ASCII candlestick chart for Freiberg
 *
 * Renders a price chart in the terminal using box drawing
 * characters. Terminals deserve nice things.
 *
 * Uses Yahoo's historical data API to fetch daily candles,
 * then scales them to fit the terminal height.
 *
 * (c) 2026 Zane Hambly. Apache 2.0.
 */

#include "freiberg.h"

/* ---- Fetch daily history from Yahoo ---- */

static int
ch_fetch(const char *sym, fb_hist_t *hist, int max)
{
    char url[256];
    char buf[FB_BUF_SZ];
    int n, count = 0;
    const char *p;

    /* 3 months of daily data */
    snprintf(url, sizeof(url),
             "https://query1.finance.yahoo.com/v8/finance/chart/%s"
             "?interval=1d&range=3mo", sym);

    n = fb_http_get(url, buf, FB_BUF_SZ);
    if (n <= 0) return 0;

    /* Find the close array in the response */
    {
        const char *closes = strstr(buf, "\"close\":[");
        const char *opens  = strstr(buf, "\"open\":[");
        const char *highs  = strstr(buf, "\"high\":[");
        const char *lows   = strstr(buf, "\"low\":[");

        if (!closes) return 0;

        /* Parse close prices */
        p = closes + 9; /* skip "close":[ */
        while (*p && *p != ']' && count < max) {
            if (*p == 'n') { /* null */
                p += 4;
                count++;
            } else if (*p >= '0' && *p <= '9') {
                hist[count].close = atof(p);
                hist[count].open  = hist[count].close;
                hist[count].high  = hist[count].close;
                hist[count].low   = hist[count].close;
                while (*p && *p != ',' && *p != ']') p++;
                count++;
            }
            if (*p == ',') p++;
        }

        /* Overlay open prices if available */
        if (opens) {
            int i = 0;
            p = opens + 8;
            while (*p && *p != ']' && i < count) {
                if (*p == 'n') { p += 4; i++; }
                else if (*p >= '0' && *p <= '9') {
                    hist[i].open = atof(p);
                    while (*p && *p != ',' && *p != ']') p++;
                    i++;
                }
                if (*p == ',') p++;
            }
        }

        /* Overlay high prices */
        if (highs) {
            int i = 0;
            p = highs + 8;
            while (*p && *p != ']' && i < count) {
                if (*p == 'n') { p += 4; i++; }
                else if (*p >= '0' && *p <= '9') {
                    hist[i].high = atof(p);
                    while (*p && *p != ',' && *p != ']') p++;
                    i++;
                }
                if (*p == ',') p++;
            }
        }

        /* Overlay low prices */
        if (lows) {
            int i = 0;
            p = lows + 7;
            while (*p && *p != ']' && i < count) {
                if (*p == 'n') { p += 4; i++; }
                else if (*p >= '0' && *p <= '9') {
                    hist[i].low = atof(p);
                    while (*p && *p != ',' && *p != ']') p++;
                    i++;
                }
                if (*p == ',') p++;
            }
        }
    }

    return count;
}

/* ---- Render ASCII candlestick chart ---- */

void
fb_chart(const char *sym)
{
    fb_hist_t hist[128];
    int n, i, r;
    double mn = 1e30, mx = -1e30;
    double range;
    int chart_h = 18;    /* rows for chart */
    int chart_w;         /* columns = number of candles */
    char grid[20][80];   /* [row][col] */
    int unicode = 0;

    /* Detect Unicode support from environment */
    {
        const char *lang = getenv("LANG");
        const char *lc   = getenv("LC_ALL");
        const char *term = getenv("WT_SESSION"); /* Windows Terminal */
        if ((lang && strstr(lang, "UTF-8")) ||
            (lc && strstr(lc, "UTF-8")) ||
            term != NULL)  /* Windows Terminal supports Unicode */
            unicode = 1;
#ifdef _WIN32
        /* Most modern Windows terminals handle UTF-8 */
        unicode = 1;
#endif
    }

    fb_clear();
    fb_bold();
    fb_color(36, -1); /* cyan */
    printf("  %s — 3 month daily chart\n", sym);
    fb_reset();
    printf("  fetching history...\n");
    fflush(stdout);

    n = ch_fetch(sym, hist, 128);
    if (n <= 0) {
        printf("  no data available\n");
        printf("\n  press any key to return\n");
        return;
    }

    /* Limit to last 60 candles (fits in terminal) */
    if (n > 60) {
        int skip = n - 60;
        int j;
        for (j = 0; j < 60; j++)
            hist[j] = hist[j + skip];
        n = 60;
    }
    chart_w = n;

    /* Find price range */
    for (i = 0; i < n; i++) {
        if (hist[i].low < mn) mn = hist[i].low;
        if (hist[i].high > mx) mx = hist[i].high;
    }
    range = mx - mn;
    if (range < 0.001) range = 1.0;

    /* Clear grid */
    memset(grid, ' ', sizeof(grid));

    /* Plot candles */
    for (i = 0; i < chart_w && i < 78; i++) {
        int o_row = (int)((1.0 - (hist[i].open - mn) / range) * (chart_h - 1));
        int c_row = (int)((1.0 - (hist[i].close - mn) / range) * (chart_h - 1));
        int h_row = (int)((1.0 - (hist[i].high - mn) / range) * (chart_h - 1));
        int l_row = (int)((1.0 - (hist[i].low - mn) / range) * (chart_h - 1));
        int top, bot;
        int bullish = (hist[i].close >= hist[i].open);

        if (o_row < 0) o_row = 0;
        if (o_row >= chart_h) o_row = chart_h - 1;
        if (c_row < 0) c_row = 0;
        if (c_row >= chart_h) c_row = chart_h - 1;
        if (h_row < 0) h_row = 0;
        if (h_row >= chart_h) h_row = chart_h - 1;
        if (l_row < 0) l_row = 0;
        if (l_row >= chart_h) l_row = chart_h - 1;

        top = o_row < c_row ? o_row : c_row;
        bot = o_row > c_row ? o_row : c_row;

        /* Wick */
        for (r = h_row; r <= l_row; r++)
            grid[r][i] = 'w';

        /* Body */
        for (r = top; r <= bot; r++)
            grid[r][i] = bullish ? 'B' : 'S';
    }

    /* Render */
    fb_clear();
    fb_bold();
    fb_color(36, -1);
    printf("  %s — 3mo daily", sym);
    fb_reset();

    {
        char hbuf[32], lbuf[32];
        fb_fmtnum(mx, 2, hbuf, sizeof(hbuf));
        fb_fmtnum(mn, 2, lbuf, sizeof(lbuf));
        fb_color(90, -1);
        printf("  H: %s  L: %s\n", hbuf, lbuf);
        fb_reset();
    }

    printf("\n");

    for (r = 0; r < chart_h; r++) {
        /* Price axis label */
        {
            double prc = mx - (range * r / (chart_h - 1));
            char pbuf[32];
            fb_fmtnum(prc, 2, pbuf, sizeof(pbuf));
            fb_color(90, -1);
            printf("%10s ", pbuf);
            fb_reset();
        }

        /* Chart row — Unicode with ASCII fallback.
         * Check LANG/LC_ALL for UTF-8 support. If your
         * terminal is from before 2005, you get hashes. */
        for (i = 0; i < chart_w && i < 78; i++) {
            char c = grid[r][i];
            if (c == 'B') {
                fb_color(32, -1); /* green = bullish */
                if (unicode)
                    printf("\xe2\x94\x83"); /* ┃ thick */
                else
                    putchar('#');
                fb_reset();
            } else if (c == 'S') {
                fb_color(31, -1); /* red = bearish */
                if (unicode)
                    printf("\xe2\x94\x83"); /* ┃ thick */
                else
                    putchar('@');
                fb_reset();
            } else if (c == 'w') {
                fb_color(90, -1); /* grey wick */
                if (unicode)
                    printf("\xe2\x94\x82"); /* │ thin */
                else
                    putchar('|');
                fb_reset();
            } else {
                putchar(' ');
            }
        }
        printf("\n");
    }

    printf("\n");
    fb_color(90, -1);
    if (unicode)
        printf("  \033[32m\xe2\x94\x83\033[0m\033[90m = bullish   \033[31m\xe2\x94\x83\033[0m\033[90m = bearish   \xe2\x94\x82 = wick\n");
    else
        printf("  # = bullish (close > open)  @ = bearish (close < open)\n");
    printf("  press any key to return");
    fb_reset();
    fflush(stdout);
}

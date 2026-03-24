/* freiberg.h -- Open-source market terminal
 *
 * Named after the German word for "free mountain."
 * Named after the German word for "free mountain."
 *
 * (c) 2026 Zane Hambly. Apache 2.0.
 */

#ifndef FREIBERG_H
#define FREIBERG_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---- Limits ---- */

#define FB_MAX_WATCH   64      /* max symbols in watchlist */
#define FB_MAX_SRC     8       /* max data sources */
#define FB_MAX_HIST    512     /* max price history entries */
#define FB_SYM_LEN     16      /* max symbol length */
#define FB_NAME_LEN    48      /* max company/asset name */
#define FB_BUF_SZ      65536   /* HTTP response buffer */

/* ---- Asset classes ---- */

#define FB_STOCK   0x01
#define FB_CRYPTO  0x02
#define FB_FX      0x04
#define FB_INDEX   0x08
#define FB_BOND    0x10
#define FB_COMM    0x20   /* commodities */

/* ---- Data quality ---- */

#define FB_Q_DELAYED   0   /* 15-20min delay */
#define FB_Q_NEAR_RT   1   /* <1min delay */
#define FB_Q_REALTIME  2   /* live feed */

/* ---- Quote ---- */

typedef struct {
    char     sym[FB_SYM_LEN];    /* ticker: AAPL, BTC-USD, NZD/USD */
    char     name[FB_NAME_LEN];  /* full name */
    double   price;              /* last price */
    double   prev_close;         /* previous close */
    double   change;             /* price change */
    double   pct;                /* percent change */
    double   high;               /* day high */
    double   low;                /* day low */
    double   volume;             /* volume */
    double   mkt_cap;            /* market cap */
    uint64_t ts;                 /* unix timestamp (millis) */
    uint8_t  src;                /* source index */
    uint8_t  quality;            /* FB_Q_* */
    uint8_t  asset;              /* FB_STOCK etc. */
    int      valid;              /* 1 if data was fetched ok */
} fb_quote_t;

/* ---- Price history point ---- */

typedef struct {
    double   close;
    double   high;
    double   low;
    double   open;
    double   volume;
    uint64_t ts;
} fb_hist_t;

/* ---- Data source ---- */

typedef int (*fb_fetch_fn)(const char *sym, fb_quote_t *out);
typedef int (*fb_hist_fn)(const char *sym, fb_hist_t *out, int max);

typedef struct {
    const char  *name;       /* "yahoo", "binance", "alphav" */
    const char  *tag;        /* "Y", "B", "A" — shown in UI */
    fb_fetch_fn  fetch;      /* fetch single quote */
    fb_hist_fn   hist;       /* fetch price history */
    uint8_t      assets;     /* bitmask of supported asset classes */
    const char  *api_key;    /* NULL if not needed */
} fb_src_t;

/* ---- Watchlist ---- */

typedef struct {
    char     sym[FB_SYM_LEN];
    uint8_t  asset;
    double   qty;         /* shares/units held (0 = watch only) */
    double   cost_basis;  /* average cost per unit */
} fb_watch_t;

/* ---- App state ---- */

typedef struct {
    fb_src_t    sources[FB_MAX_SRC];
    int         n_src;

    fb_watch_t  watch[FB_MAX_WATCH];
    int         n_watch;

    fb_quote_t  quotes[FB_MAX_WATCH];

    /* Price history ring buffer for sparklines */
    double      hist[FB_MAX_WATCH][24];  /* last 24 prices */
    int         hist_n[FB_MAX_WATCH];    /* entries used */
    int         hist_i[FB_MAX_WATCH];    /* write index */

    int         sel;          /* selected row in watchlist */
    int         running;
    int         portfolio;    /* portfolio mode */
    int         width;        /* terminal width */
    int         height;       /* terminal height */
    int         refresh_sec;  /* refresh interval */
} fb_app_t;

/* ---- Public API ---- */

/* Sources */
int  fb_yahoo(const char *sym, fb_quote_t *out);
int  fb_binance(const char *sym, fb_quote_t *out);

/* Core */
void fb_init(fb_app_t *app);
int  fb_fetch_all(fb_app_t *app);
int  fb_add_watch(fb_app_t *app, const char *sym, uint8_t asset);

/* Terminal rendering */
void fb_clear(void);
void fb_move(int row, int col);
void fb_color(int fg, int bg);
void fb_reset(void);
void fb_bold(void);
void fb_dim(void);
void fb_render(fb_app_t *app);
void fb_header(fb_app_t *app);
void fb_watchlist(fb_app_t *app);
void fb_status(fb_app_t *app, const char *msg);

/* Utilities */
uint64_t fb_now_ms(void);
int  fb_http_get(const char *url, char *buf, int bufsz);
char *fb_fmtnum(double val, int decimals, char *buf, int bufsz);
char *fb_spark(const double *vals, int n, char *buf, int bufsz);
int  fb_mkt_status(void);
const char *fb_mkt_str(int status);

/* Chart */
void fb_chart(const char *sym);


/* Config file */
int  fb_cfg_load(fb_app_t *app);
int  fb_cfg_save(const fb_app_t *app);

#endif /* FREIBERG_H */

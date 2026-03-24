/* fb_core.c -- Core logic for Freiberg
 *
 * Watchlist management, source fallback, fetch orchestration.
 *
 * (c) 2026 Zane Hambly. Apache 2.0.
 */

#include "freiberg.h"

void
fb_init(fb_app_t *app)
{
    memset(app, 0, sizeof(*app));

    /* Register Yahoo as first source */
    app->sources[0].name   = "yahoo";
    app->sources[0].tag    = "Y";
    app->sources[0].fetch  = fb_yahoo;
    app->sources[0].hist   = NULL;
    app->sources[0].assets = FB_STOCK | FB_CRYPTO | FB_FX | FB_INDEX;
    app->n_src = 1;

    app->sel = 0;
    app->running = 1;
    app->refresh_sec = 30;
}

int
fb_add_watch(fb_app_t *app, const char *sym, uint8_t asset)
{
    if (app->n_watch >= FB_MAX_WATCH) return -1;

    strncpy(app->watch[app->n_watch].sym, sym, FB_SYM_LEN - 1);
    app->watch[app->n_watch].sym[FB_SYM_LEN - 1] = '\0';
    app->watch[app->n_watch].asset = asset;

    /* Pre-fill quote symbol */
    strncpy(app->quotes[app->n_watch].sym, sym, FB_SYM_LEN - 1);
    app->quotes[app->n_watch].sym[FB_SYM_LEN - 1] = '\0';

    app->n_watch++;
    return 0;
}

int
fb_fetch_all(fb_app_t *app)
{
    int i, s, fetched = 0;

    for (i = 0; i < app->n_watch; i++) {
        fb_quote_t *q = &app->quotes[i];
        const char *sym = app->watch[i].sym;
        int got = 0;

        /* Try each source in order until one works */
        for (s = 0; s < app->n_src && !got; s++) {
            fb_src_t *src = &app->sources[s];

            /* Check if source supports this asset class */
            if (!(src->assets & app->watch[i].asset))
                continue;

            if (src->fetch && src->fetch(sym, q) == 0) {
                q->src = (uint8_t)s;
                got = 1;
                fetched++;
            }
        }

        if (!got) {
            q->valid = 0;
        }

        /* Record price in history ring buffer for sparklines */
        if (q->valid && q->price > 0.0) {
            int hi = app->hist_i[i];
            app->hist[i][hi] = q->price;
            app->hist_i[i] = (hi + 1) % 24;
            if (app->hist_n[i] < 24) app->hist_n[i]++;
        }
    }

    return fetched;
}

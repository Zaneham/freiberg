/* fb_config.c -- Config file for Freiberg
 *
 * Saves and loads watchlist from ~/.freiberg (or %USERPROFILE%/.freiberg
 * on Windows). One symbol per line, optional :qty for portfolio mode.
 *
 * Format:
 *   AAPL
 *   BTC-USD
 *   AIR.NZ:1000
 *   # comments start with hash
 *
 * (c) 2026 Zane Hambly. Apache 2.0.
 */

#include "freiberg.h"

static const char *
fb_cfgpath(char *buf, int bufsz)
{
    const char *home;

#ifdef _WIN32
    home = getenv("USERPROFILE");
#else
    home = getenv("HOME");
#endif

    if (!home) return NULL;
    snprintf(buf, (size_t)bufsz, "%s/.freiberg", home);
    return buf;
}

int
fb_cfg_load(fb_app_t *app)
{
    char path[512];
    char line[128];
    FILE *fp;
    int count = 0;

    if (!fb_cfgpath(path, sizeof(path))) return 0;

    fp = fopen(path, "r");
    if (!fp) return 0;

    while (fgets(line, sizeof(line), fp) && count < FB_MAX_WATCH) {
        char sym[FB_SYM_LEN];
        double qty = 0.0;
        uint8_t asset = FB_STOCK;
        char *nl, *colon;

        /* Strip newline */
        nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        nl = strchr(line, '\r');
        if (nl) *nl = '\0';

        /* Skip comments and blanks */
        if (line[0] == '#' || line[0] == '\0') continue;

        /* Parse SYM or SYM:QTY */
        colon = strchr(line, ':');
        if (colon) {
            int slen = (int)(colon - line);
            if (slen >= FB_SYM_LEN) slen = FB_SYM_LEN - 1;
            memcpy(sym, line, (size_t)slen);
            sym[slen] = '\0';
            qty = atof(colon + 1);
        } else {
            strncpy(sym, line, FB_SYM_LEN - 1);
            sym[FB_SYM_LEN - 1] = '\0';
        }

        /* Guess asset class */
        if (strstr(sym, "-USD") || strstr(sym, "-BTC"))
            asset = FB_CRYPTO;
        else if (strstr(sym, "=X"))
            asset = FB_FX;
        else if (sym[0] == '^')
            asset = FB_INDEX;

        fb_add_watch(app, sym, asset);
        if (qty > 0.0 && app->n_watch > 0) {
            app->watch[app->n_watch - 1].qty = qty;
            app->portfolio = 1;
        }
        count++;
    }

    fclose(fp);
    return count;
}

int
fb_cfg_save(const fb_app_t *app)
{
    char path[512];
    FILE *fp;
    int i;

    if (!fb_cfgpath(path, sizeof(path))) return -1;

    fp = fopen(path, "w");
    if (!fp) return -1;

    fprintf(fp, "# freiberg watchlist\n");
    for (i = 0; i < app->n_watch; i++) {
        if (app->watch[i].qty > 0.0)
            fprintf(fp, "%s:%.4f\n", app->watch[i].sym, app->watch[i].qty);
        else
            fprintf(fp, "%s\n", app->watch[i].sym);
    }

    fclose(fp);
    return 0;
}

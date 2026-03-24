/* fb_term.c -- Terminal rendering for Freiberg
 *
 * Raw ANSI escape codes. No ncurses, no pdcurses, no
 * dependencies. Works in any terminal that was made after
 * approximately 1978. Which is all of them.
 *
 * (c) 2026 Zane Hambly. Apache 2.0.
 */

#include "freiberg.h"

/* ---- ANSI helpers ---- */

void fb_clear(void)  { printf("\033[2J\033[H"); }
void fb_reset(void)  { printf("\033[0m"); }
void fb_bold(void)   { printf("\033[1m"); }
void fb_dim(void)    { printf("\033[2m"); }

void fb_move(int row, int col)
{
    printf("\033[%d;%dH", row, col);
}

void fb_color(int fg, int bg)
{
    if (bg >= 0)
        printf("\033[%d;%dm", fg, bg);
    else
        printf("\033[%dm", fg);
}

/* ---- Colour shortcuts ---- */

#define C_GREEN   32
#define C_RED     31
#define C_YELLOW  33
#define C_BLUE    34
#define C_CYAN    36
#define C_WHITE   37
#define C_GREY    90
#define C_BBLK    40   /* bg black */

/* ---- Header bar ---- */

void fb_header(fb_app_t *app)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char ts[32];

    (void)app;
    strftime(ts, sizeof(ts), "%H:%M:%S", t);

    fb_move(1, 1);
    fb_bold();
    fb_color(C_CYAN, -1);
    printf("  FREIBERG");
    fb_reset();
    fb_dim();
    printf("  free market terminal");
    fb_reset();

    /* Market status */
    {
        int mst = fb_mkt_status();
        int mc = (mst == 2) ? C_GREEN : (mst == 1 || mst == 3) ? C_YELLOW : C_RED;
        fb_move(1, 35);
        fb_color(mc, -1);
        printf(" %s ", fb_mkt_str(mst));
        fb_reset();
    }

    fb_move(1, 60);
    fb_color(C_GREY, -1);
    printf("%s", ts);
    fb_reset();

    /* divider */
    fb_move(2, 1);
    fb_color(C_GREY, -1);
    {
        int i;
        for (i = 0; i < 78; i++) putchar('-');
    }
    fb_reset();
}

/* ---- Watchlist table ---- */

void fb_watchlist(fb_app_t *app)
{
    int row = 3;
    int i;

    /* Column headers */
    fb_move(row, 1);
    fb_bold();
    fb_color(C_WHITE, -1);
    if (app->portfolio)
        printf("  %-10s %12s %10s %8s %10s %12s  %s",
               "SYMBOL", "PRICE", "CHANGE", "%", "QTY", "VALUE", "SRC");
    else
        printf("  %-10s %12s %10s %8s  %8s  %8s  %s",
               "SYMBOL", "PRICE", "CHANGE", "%", "HIGH", "LOW", "SRC");
    fb_reset();
    row++;

    /* Quotes */
    for (i = 0; i < app->n_watch; i++) {
        fb_quote_t *q = &app->quotes[i];
        int is_sel = (i == app->sel);
        int color;
        const char *tag = "?";

        fb_move(row, 1);

        /* Selection indicator */
        if (is_sel) {
            fb_bold();
            printf("> ");
        } else {
            printf("  ");
        }

        /* Symbol */
        fb_color(C_WHITE, -1);
        fb_bold();
        printf("%-10s", q->sym);
        fb_reset();

        if (!q->valid) {
            fb_color(C_GREY, -1);
            printf(" %12s", "--");
            fb_reset();
            row++;
            continue;
        }

        /* Price — formatted with commas */
        {
            char pbuf[32];
            fb_fmtnum(q->price, 2, pbuf, sizeof(pbuf));
            printf(" %12s", pbuf);
        }

        /* Change + percent — green if up, red if down */
        color = q->change >= 0 ? C_GREEN : C_RED;
        fb_color(color, -1);
        {
            char cbuf[32];
            fb_fmtnum(q->change, 2, cbuf, sizeof(cbuf));
            printf(" %s%10s %+7.2f%%",
                   q->change >= 0 ? "+" : "", cbuf, q->pct);
        }
        fb_reset();

        /* High/Low or Portfolio columns */
        if (app->portfolio && app->watch[i].qty > 0.0) {
            double value = q->price * app->watch[i].qty;
            char vbuf[32], qbuf[32];
            fb_fmtnum(app->watch[i].qty, 2, qbuf, sizeof(qbuf));
            fb_fmtnum(value, 2, vbuf, sizeof(vbuf));
            fb_color(C_GREY, -1);
            printf(" %10s", qbuf);
            fb_color(C_WHITE, -1);
            printf(" %12s", vbuf);
        } else {
            fb_color(C_GREY, -1);
            {
                char hbuf[32], lbuf[32];
                fb_fmtnum(q->high, 2, hbuf, sizeof(hbuf));
                fb_fmtnum(q->low, 2, lbuf, sizeof(lbuf));
                printf("  %8s  %8s", hbuf, lbuf);
            }
        }
        fb_reset();

        /* Source tag */
        if (q->src < (uint8_t)app->n_src)
            tag = app->sources[q->src].tag;

        fb_dim();
        printf("  [%s]", tag);
        if (q->quality == FB_Q_DELAYED)
            printf(" d");
        else if (q->quality == FB_Q_REALTIME)
            printf(" rt");
        fb_reset();

        /* Sparkline from price history */
        if (app->hist_n[i] > 1) {
            char spk[128];
            /* Build ordered array from ring buffer */
            double vals[24];
            int si, sn = app->hist_n[i];
            int start = (app->hist_i[i] - sn + 24) % 24;
            for (si = 0; si < sn; si++)
                vals[si] = app->hist[i][(start + si) % 24];
            fb_spark(vals, sn, spk, sizeof(spk));
            printf(" %s", spk);
        }

        row++;
    }
}

/* ---- Status bar ---- */

void fb_status(fb_app_t *app, const char *msg)
{
    (void)app;
    fb_move(24, 1);
    fb_color(C_GREY, -1);
    printf("  %s", msg);
    fb_reset();
    printf("\033[K"); /* clear to end of line */
}

/* ---- Full render ---- */

void fb_render(fb_app_t *app)
{
    fb_clear();
    fb_header(app);
    fb_watchlist(app);

    {
        char status[128];
        snprintf(status, sizeof(status),
                 "q:quit  r:refresh  s:save  j/k:nav  enter:chart  |  %d syms  |  %ds",
                 app->n_watch, app->refresh_sec);
        fb_status(app, status);
    }

    fflush(stdout);
}

/* main.c -- Freiberg entry point
 *
 * Free mountain. Free market data.
 *
 * (c) 2026 Zane Hambly. Apache 2.0.
 */

#include "freiberg.h"

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
static void fb_rawmode(void) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    GetConsoleMode(h, &mode);
    SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}
static int fb_kbhit(void) { return _kbhit(); }
static int fb_getch(void) { return _getch(); }
static void fb_sleep(int sec) { Sleep((DWORD)(sec * 1000)); }
#else
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
static struct termios fb_orig;
static void fb_rawmode(void) {
    struct termios raw;
    tcgetattr(STDIN_FILENO, &fb_orig);
    raw = fb_orig;
    raw.c_lflag &= (unsigned)~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
}
static int fb_kbhit(void) {
    struct timeval tv = {0, 0};
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}
static int fb_getch(void) { return getchar(); }
static void fb_sleep(int sec) { sleep((unsigned)sec); }
#endif

static void
usage(void)
{
    printf("freiberg -- free market terminal\n\n");
    printf("usage: freiberg [options] [symbols...]\n\n");
    printf("examples:\n");
    printf("  freiberg AAPL MSFT GOOGL            US stocks\n");
    printf("  freiberg BTC-USD ETH-USD            crypto\n");
    printf("  freiberg NZDUSD=X AUDUSD=X          forex\n");
    printf("  freiberg ^GSPC ^NZ50                indices\n");
    printf("  freiberg AIR.NZ SPK.NZ FPH.NZ       NZX stocks\n\n");
    printf("options:\n");
    printf("  --csv           output as CSV (no terminal UI)\n");
    printf("  --portfolio     show holdings + P&L (use SYM:QTY format)\n");
    printf("  --refresh N     refresh interval in seconds (default: 30)\n\n");
    printf("portfolio example:\n");
    printf("  freiberg --portfolio AAPL:10 MSFT:5 BTC-USD:0.5\n\n");
    printf("keys:\n");
    printf("  q     quit\n");
    printf("  r     refresh now\n");
    printf("  j/k   navigate up/down\n\n");
    printf("free as in freiberg.\n");
}

/* ---- CSV output mode (non-interactive) ---- */

static void
csv_dump(fb_app_t *app)
{
    int i;
    fb_fetch_all(app);

    printf("symbol,price,change,pct,high,low,volume,source,quality\n");
    for (i = 0; i < app->n_watch; i++) {
        fb_quote_t *q = &app->quotes[i];
        const char *tag = (q->src < (uint8_t)app->n_src) ?
            app->sources[q->src].tag : "?";
        if (!q->valid) {
            printf("%s,,,,,,,ERR,\n", q->sym);
            continue;
        }
        printf("%s,%.2f,%.2f,%.2f,%.2f,%.2f,%.0f,%s,%d\n",
               q->sym, q->price, q->change, q->pct,
               q->high, q->low, q->volume, tag, q->quality);
    }
}

int
main(int argc, char **argv)
{
    fb_app_t app;
    int i;
    int csv_mode = 0;
    int portfolio_mode = 0;

    if (argc < 2) {
        usage();
        return 0;
    }

    fb_init(&app);

    /* Parse args */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--csv") == 0) {
            csv_mode = 1;
            continue;
        }
        if (strcmp(argv[i], "--portfolio") == 0) {
            portfolio_mode = 1;
            app.portfolio = 1;
            continue;
        }
        if (strcmp(argv[i], "--refresh") == 0 && i + 1 < argc) {
            app.refresh_sec = atoi(argv[++i]);
            if (app.refresh_sec < 5) app.refresh_sec = 5;
            continue;
        }
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            usage();
            return 0;
        }

        /* Symbol — possibly with :QTY for portfolio mode */
        {
            uint8_t asset = FB_STOCK;
            const char *arg = argv[i];
            char sym[FB_SYM_LEN];
            double qty = 0.0;
            const char *colon = strchr(arg, ':');

            if (colon && portfolio_mode) {
                int slen = (int)(colon - arg);
                if (slen >= FB_SYM_LEN) slen = FB_SYM_LEN - 1;
                memcpy(sym, arg, (size_t)slen);
                sym[slen] = '\0';
                qty = atof(colon + 1);
            } else {
                strncpy(sym, arg, FB_SYM_LEN - 1);
                sym[FB_SYM_LEN - 1] = '\0';
            }

            /* Guess asset class */
            if (strstr(sym, "-USD") || strstr(sym, "-BTC"))
                asset = FB_CRYPTO;
            else if (strstr(sym, "=X"))
                asset = FB_FX;
            else if (sym[0] == '^')
                asset = FB_INDEX;

            fb_add_watch(&app, sym, asset);

            /* Set portfolio qty on last added */
            if (qty > 0.0 && app.n_watch > 0)
                app.watch[app.n_watch - 1].qty = qty;
        }
    }

    /* Load config if no symbols were given on command line */
    if (app.n_watch == 0) {
        int loaded = fb_cfg_load(&app);
        if (loaded > 0)
            printf("freiberg: loaded %d symbols from config\n", loaded);
    }

    if (app.n_watch == 0) {
        printf("freiberg: no symbols. use: freiberg AAPL BTC-USD\n");
        return 0;
    }

    /* CSV mode — dump and exit */
    if (csv_mode) {
        csv_dump(&app);
        return 0;
    }

    fb_rawmode();

    /* Initial fetch */
    fb_render(&app);
    fb_status(&app, "fetching...");
    fflush(stdout);
    fb_fetch_all(&app);
    fb_render(&app);

    /* Main loop */
    while (app.running) {
        int elapsed = 0;

        /* Poll for input while waiting for refresh */
        while (elapsed < app.refresh_sec && app.running) {
            if (fb_kbhit()) {
                int ch = fb_getch();
                switch (ch) {
                case 'q': case 'Q':
                    app.running = 0;
                    break;
                case 'r': case 'R':
                    fb_status(&app, "refreshing...");
                    fflush(stdout);
                    fb_fetch_all(&app);
                    fb_render(&app);
                    elapsed = 0;
                    break;
                case 'j': case 'J':
                    if (app.sel < app.n_watch - 1) app.sel++;
                    fb_render(&app);
                    break;
                case 'k': case 'K':
                    if (app.sel > 0) app.sel--;
                    fb_render(&app);
                    break;
                case 's': case 'S':
                    fb_cfg_save(&app);
                    fb_status(&app, "watchlist saved to ~/.freiberg");
                    fflush(stdout);
                    break;
                case '\r': case '\n':
                    /* Enter — show chart for selected symbol */
                    if (app.sel >= 0 && app.sel < app.n_watch) {
                        fb_chart(app.watch[app.sel].sym);
                        fflush(stdout);
                        /* Wait for keypress to return */
                        while (!fb_kbhit()) fb_sleep(1);
                        fb_getch();
                        fb_render(&app);
                    }
                    break;
                default:
                    break;
                }
            }
            fb_sleep(1);
            elapsed++;
        }

        /* Auto refresh */
        if (app.running) {
            fb_status(&app, "refreshing...");
            fflush(stdout);
            fb_fetch_all(&app);
            fb_render(&app);
        }
    }

    /* Cleanup */
    fb_clear();
    fb_reset();
    printf("freiberg: goodbye\n");

    return 0;
}

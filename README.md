# Freiberg

Free market terminal. A learning exercise in C, finance APIs, and terminal rendering.

![Freiberg terminal](screenshot.png)

## What It Does

Live market data in your terminal. Stocks, crypto, forex, indices. Auto-refreshing. Source-tagged. No account needed.

## Quick Start

```bash
make
./freiberg AAPL BTC-USD NZDUSD=X ^GSPC AIR.NZ
```

## Common Commands

```bash
# US stocks
./freiberg AAPL MSFT GOOGL AMZN TSLA

# Crypto
./freiberg BTC-USD ETH-USD SOL-USD

# Forex
./freiberg NZDUSD=X AUDUSD=X EURUSD=X GBPUSD=X

# NZX
./freiberg AIR.NZ SPK.NZ FPH.NZ MEL.NZ

# ASX
./freiberg BHP.AX CBA.AX CSL.AX

# Indices
./freiberg ^GSPC ^DJI ^IXIC ^NZ50 ^AXJO

# Portfolio mode — track your holdings
./freiberg --portfolio AAPL:10 MSFT:5 BTC-USD:0.5 AIR.NZ:1000

# CSV export — pipe to anything
./freiberg --csv AAPL BTC-USD > prices.csv

# Custom refresh interval
./freiberg --refresh 10 AAPL BTC-USD
```

## Keyboard

| Key | Action |
|-----|--------|
| `j` / `k` | Navigate up / down |
| `Enter` | Candlestick chart for selected symbol |
| `r` | Refresh now |
| `s` | Save watchlist to ~/.freiberg |
| `q` | Quit |

## Features

**Live data** from Yahoo Finance. Every quote is tagged with its source `[Y]` and quality (`d` = delayed, `rt` = realtime) so you always know where your data came from and how fresh it is.

**Number formatting.** Commas where they should be. `70,832.52` not `70832.52`.

**Market status.** Header shows `OPEN`, `CLOSED`, `PRE-MARKET`, or `AFTER-HOURS` based on NYSE/NASDAQ hours.

**Portfolio mode.** Pass `SYM:QTY` to see your holdings, quantities, and total value. `--portfolio AAPL:10 BTC-USD:0.5` shows what your positions are worth right now.

**Candlestick charts.** Press Enter on any symbol to see a 3-month daily chart rendered in Unicode (with ASCII fallback for older terminals). Green for bullish, red for bearish.

**Sparklines.** Price history appears next to each symbol as the session progresses.

**CSV export.** `--csv` dumps everything to stdout. Pipe it to a file, to `jq`, to Excel, to whatever.

**Config file.** Press `s` to save your watchlist to `~/.freiberg`. Next time you run `freiberg` with no arguments it loads automatically. Supports portfolio quantities too.

## Data Sources

Freiberg is built with a fallback source architecture. If one source fails, it tries the next.

```
Source 1: Yahoo Finance [Y]  — stocks, crypto, forex, indices
Source 2: (planned) Binance [B]  — real-time crypto
Source 3: (planned) Alpha Vantage [A]  — stocks, forex
```

Every quote carries provenance — you always know which source provided the data and at what quality level.

## Building

```bash
make          # build
make clean    # clean
```

Requires `gcc` and `curl`. 

## How It Works

8 source files,  around 900 lines of C:

```
src/
  main.c        CLI, keyboard loop, arg parsing
  fb_core.c     watchlist management, source fallback, fetch orchestration
  fb_term.c     ANSI terminal rendering
  fb_http.c     HTTP via curl (the only external dependency)
  fb_yahoo.c    Yahoo Finance API
  fb_util.c     number formatting, sparklines, market status
  fb_config.c   ~/.freiberg config file
  fb_chart.c    ASCII/Unicode candlestick charts
```

## License

Apache 2.0.

# AlgoTrade-X

AlgoTrade-X is a C++17 systems project that ingests Binance market data — over REST by default, or realtime WebSocket when built with optional Boost.Beast support — and applies classical computer science algorithms to the problem of live market analysis. It is not a trading bot, and it does not place orders. The core idea is adaptive algorithm selection: a Decision Engine profiles each workload and picks the algorithm best suited to it, rather than running everything unconditionally.

## Key Highlights

- Realtime Binance WebSocket streaming via Boost.Beast (`WebSocketBeastClient`), with REST as the default live-snapshot path
- Thread-safe `MarketDataCache` for concurrent ticker updates and snapshot reads
- Bellman-Ford arbitrage detection with super-source handling for negative-cycle search across FX pairs
- Fenwick tree order-book indexing (1,000 price buckets) for O(log n) updates and range queries
- Dynamic programming execution optimizer for selling `I` units over `T` timesteps, benchmarked against a greedy baseline
- A Decision Engine that estimates each workload's operation count against a 10⁸ ops/s budget and dispatches accordingly — live profiles are derived from the current book and graph, not hardcoded
- VariantForge: startup correctness checks and micro-benchmarks comparing brute/sqrt/Fenwick, Bellman-Ford/SPFA, and greedy/DP on synthetic workloads
- A separate stress-test mode with scenarios sized to exercise every Decision Engine branch
- Analysis only — no order placement, no exchange trading API integration, no paper trading, no backtesting

## Motivation

Most public algorithmic trading repositories fall into one of two categories: indicator libraries, or backtests wrapped around a machine learning model. AlgoTrade-X started from a different angle. Market data streams are one of the more accessible sources of realtime, high-frequency data available to an individual developer, which makes them a reasonable testbed for classical algorithms rather than finance-specific techniques.

Triangular arbitrage detection is a negative-cycle problem. Order-book depth aggregation is a prefix-sum problem. Execution planning under a timestep constraint is a scheduling problem. AlgoTrade-X works through those mappings directly, with a Decision Engine that treats algorithm selection itself as something to estimate and reason about — using an operation-count budget rather than picking one algorithm and hardcoding it.

## Architecture

```
Binance WebSocket
    ↓
WebSocketBeastClient
    ↓
BinanceStreamParser
    ↓
MarketDataCache
    ↓
MarketSnapshot
    ↓
Decision Engine
    ↓
Bellman-Ford / Fenwick / DP
```

REST is the default live path and remains available independent of the WebSocket build: it builds a full `MarketSnapshot` directly from Binance public endpoints before the analysis pipeline runs. The WebSocket path, when enabled, feeds the same `MarketDataCache` through `BinanceStreamParser`, with reads and writes guarded by a `std::shared_mutex`.

## Core Algorithms

| Algorithm | Problem | Where used |
|---|---|---|
| Fenwick tree | Indexed order book (1,000 price buckets) | `main.cpp` `OrderBook`, live profile A when `N ≥ 1000` |
| Brute / Sqrt / Fenwick | Range-sum comparison on synthetic data | `variantforge_engine.cpp`, startup checks and stress mode |
| Bellman-Ford (+ super-source) | Arbitrage / negative-cycle detection | `arbitrage_negative_cycle()` live; BF/SPFA variants in stress mode |
| DP / Greedy | Sell `I` units over `T` timesteps | Live + stress (`exec_I ≤ exec_T`) |

**Bellman-Ford** runs with a super-source added to the FX graph to search for negative cycles, which correspond to triangular arbitrage. The live scan produces two figures: a *theoretical* value from mid-price tickers, and an *executable* value from bid/ask (`bookTicker` plus BTC depth) with a 0.1% fee applied per leg. If bid/ask data is unavailable, the scan still runs and reports theoretical output only.

**Fenwick tree** backs a 1,000-bucket indexed order book (`OrderBook` in `main.cpp`), giving O(log n) point updates and range queries instead of recomputing cumulative depth on every tick. It's also one of three approaches (brute force, sqrt decomposition, Fenwick) benchmarked against each other on synthetic range-sum workloads at startup and during stress testing.

**Dynamic programming** solves the problem of selling `I` units across `T` timesteps under the constraint `exec_I ≤ exec_T`, and is compared against a greedy baseline in both the live and stress paths.

**Decision Engine** estimates the operation count each workload would require and checks it against a 10⁸ ops/s budget — a competitive-programming-style estimate — then selects the matching algorithm. Live profiles come from the current order book and FX graph rather than a fixed formula like `V*(V-1)`.

## Features

- Real-time Binance WebSocket streaming with Boost.Beast
- REST fallback support for live market snapshots
- Thread-safe `MarketDataCache` for ticker updates and snapshot reads
- Live `MarketSnapshot` generation from Binance REST data
- Automatic snapshot rebuilding from ticker updates
- Bellman-Ford arbitrage detection with super-source handling
- Fenwick tree order-book processing
- Dynamic programming execution optimizer
- Decision Engine that selects algorithms based on workload
- Executable vs. theoretical arbitrage comparison
- Stress testing mode
- Live monitoring mode
- VariantForge startup checks and synthetic micro-benchmarks

## Current Capabilities

- Live WebSocket market data
- Thread-safe realtime cache
- Snapshot rebuilding
- Executable market snapshots
- Adaptive algorithm selection
- Bellman-Ford arbitrage analysis
- Fenwick tree order-book processing
- Dynamic programming execution optimization

## Current Limitations

- Does **not** place real trades
- Does **not** connect to exchange trading APIs
- Does **not** perform paper trading
- Does **not** include backtesting
- Uses ticker-level data instead of full depth reconstruction
- Intended as an educational and research prototype

## Project Structure

```text
AlgoTrade-X/
├── CMakeLists.txt
├── README.md
├── AlgoTrade-X.cbp
├── docs/
│   └── realtime_architecture.md
├── src/
│   ├── fetcher.cpp
│   ├── main.cpp
│   ├── market_snapshot.h
│   ├── parser.cpp
│   ├── variantforge_engine.cpp
│   ├── websocket_feed.cpp
│   └── realtime/
│       ├── binance_stream_parser.cpp
│       ├── binance_stream_parser.h
│       ├── connection_state.h
│       ├── market_data_cache.cpp
│       ├── market_data_cache.h
│       ├── realtime_config.h
│       ├── realtime_interfaces.h
│       ├── websocket_beast_client.cpp
│       ├── websocket_beast_client.h
│       ├── websocket_client.cpp
│       ├── websocket_client.h
│       └── websocket_update.h
└── stress_results.csv
```

## Build Instructions

**Prerequisites:** Windows, CMake 3.10+, MinGW, nlohmann/json, and — for the optional WebSocket build — Boost.Beast and OpenSSL.

```bash
git clone https://github.com/Mr-Abhinav-Pandey/AlgoTrade-X.git
cd AlgoTrade-X
mkdir build && cd build
cmake .. -G "MinGW Makefiles"
mingw32-make
```

Standard build uses the REST live path.

```bash
cmake .. -G "MinGW Makefiles" -DBUILD_WITH_BOOST_BEAST=OFF
mingw32-make
```

Build with realtime WebSocket support:

```bash
cmake .. -G "MinGW Makefiles" -DBUILD_WITH_BOOST_BEAST=ON
mingw32-make
```

**Code::Blocks:** open `AlgoTrade-X.cbp`; sources are under `src/`. `variantforge_engine.cpp` is included by `main.cpp` and not compiled as a separate translation unit.

## Usage

Run from the repo root:

```bash
echo 1 | .\bin\AlgoTradeX.exe    # live monitor (Ctrl+C to stop)
echo 2 | .\bin\AlgoTradeX.exe    # stress only (offline after fetch at startup)
echo 3 | .\bin\AlgoTradeX.exe    # stress first, then live monitor
```

Executable path is `bin/AlgoTradeX.exe`, not `build/bin`.

1. **Live Monitor** — starts the live analysis loop: order-book processing, arbitrage checks, and execution comparison against Binance market data.
2. **Stress Test** — runs synthetic workloads sized to exercise each Decision Engine branch and benchmark the selected algorithms.
3. **Both** — runs the stress test first, then starts the live monitor.

VariantForge's correctness checks and micro-benchmarks run automatically at startup, ahead of all three modes.

## Example Output

```
==================================================
AlgoTrade-X — Live Monitor
==================================================
[Generation #482]  Snapshot: 2026-07-01T14:32:07Z
Executable Ready: YES

--- Market State ---
BTCUSDT   bid: 61,204.10   ask: 61,205.80
ETHUSDT   bid: 3,412.55    ask: 3,413.20
ETHBTC    bid: 0.05575     ask: 0.05577

--- Bellman-Ford Arbitrage ---
Cycle checked: BTC -> ETH -> USDT -> BTC
Theoretical cycle (mid price): NONE DETECTED
Executable cycle (bid/ask, 0.1% fee/leg): NONE DETECTED

--- Decision Engine ---
Selected algorithm: Fenwick Tree (order-book delta mode)
Reason: N >= 1000 buckets, high update frequency

--- Execution Comparison ---
Executable arbitrage:   NOT TRADABLE
Theoretical arbitrage:  NOT TRADABLE
Signal: HOLD
==================================================
```

## Roadmap

- Full order-book reconstruction
- Better arbitrage modelling
- Risk management
- Paper trading
- Backtesting
- Execution engine

## Learning Objectives

- **Realtime systems** — consuming and reacting to a continuous, out-of-order data feed
- **Multithreading** — coordinating a network thread and analysis code over shared state via `std::shared_mutex`
- **Systems programming** — CMake configuration, conditional builds, and Windows networking (`wininet`)
- **Graph algorithms** — Bellman-Ford with a super-source, applied to negative-cycle detection
- **Data structures** — a Fenwick tree applied to a live, bucketed order book
- **Algorithm selection as estimation** — treating a 10⁸ ops/s budget as a live input to a decision, rather than fixing one algorithm ahead of time

## Disclaimer

This project is an educational systems-engineering project. It is **not** intended to provide financial advice, generate trading signals for real use, or execute real trades. Nothing in this repository should be used to make actual trading decisions.

## Author

Abhinav Pandey, JIIT, Noida, India
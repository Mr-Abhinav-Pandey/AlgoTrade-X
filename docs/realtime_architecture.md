# Realtime Streaming Architecture

Build live MarketSnapshots from Binance market data while keeping networking completely independent from the trading engine.

## Big Picture

```text
Binance WebSocket
  │
  ▼
WebSocketBeastClient
  │
  ▼
BinanceStreamParser
  │
  ▼
RawTickerUpdate
  │
  ▼
MarketDataCache
  │
  ▼
MarketSnapshot
  │
  ▼
DecisionEngine
  │
  ▼
Bellman-Ford
Fenwick Tree
Dynamic Programming
```

```text
REST API
  │
  ▼
MarketSnapshot
```

BOTH paths produce `MarketSnapshot`.

## Responsibilities

### IWebSocketClient

Input:

Binance websocket messages

Output:

Raw websocket payloads and connection state

Responsible for:

- connect
- disconnect
- subscribe
- read loop
- reconnect support

Knows NOTHING about:

- algorithms
- MarketSnapshot construction
- trading logic

### BinanceStreamParser

Input:

Raw Binance websocket payloads

Output:

`RawTickerUpdate` and depth events

Responsible for:

- parsing `24hrTicker`
- parsing `bookTicker`
- parsing `depthUpdate`
- producing `RawTickerUpdate`

Knows NOTHING about:

- sockets
- cache state
- algorithms

### MarketDataCache

Input:

`RawTickerUpdate` and snapshot updates

Output:

Latest `MarketSnapshot`

Responsible for:

- thread-safe ticker storage
- snapshot rebuilding
- generation tracking
- computing `executable_ready`

Knows NOTHING about:

- websocket transport
- parser internals
- algorithm selection

### MarketSnapshot

Input:

Completed market state from cache or REST

Output:

Immutable snapshot for analysis

Responsible for:

- holding prices
- holding bid/ask data
- holding `generation`
- holding `assembled_ms`

Knows NOTHING about:

- websocket transport
- cache mutation
- algorithm choice

### DecisionEngine

Input:

`MarketSnapshot`

Output:

Selected algorithm path

Responsible for:

- algorithm selection
- workload profiling
- choosing Bellman-Ford, Fenwick Tree, or Dynamic Programming

Knows NOTHING about:

- websocket code
- parser code
- cache internals

## Data Ownership

| Component | Owns | Does NOT Own |
|---|---|---|
| Parser | RawTickerUpdate | Snapshots |
| Cache | Latest ticker state | Algorithms |
| DecisionEngine | Algorithm selection | WebSocket |

## Configuration

- `WebSocketClientConfig`
  - `uri` - target Binance websocket base endpoint.
  - `initial_streams` - initial market data channels.
  - `reconnect_attempts`, `reconnect_backoff_ms`, `auto_reconnect`.

- `StreamManagerConfig`
  - `symbols` - subscribed market symbols.
  - `depth` - optional orderbook depth for stream handling.
  - `update_interval_ms` - processing cadence.

- `MarketDataCacheConfig`
  - `max_symbols` - cache capacity.
  - `keep_snapshot_history` - whether to retain recent snapshots.
  - `history_depth` - number of snapshots to preserve.

- `RealtimeConfig`
  - Aggregates websocket, stream, and cache settings.
  - Includes `enable_realtime_mode`, `scan_interval_ms`, `venue_name`, `app_name`.

## Threading Model

```text
WebSocket Thread
  │
  ▼
Parser
  │
  ▼
update_ticker()
  │
  ▼
MarketDataCache
  │
  ▼
shared_mutex
  │
  ▼
Readers
```

- one writer
- multiple readers
- `shared_mutex`
- complete snapshots only
- generation counter

## Why this design?

```text
BAD

Algorithms
   ▲
   │
WebSocket

GOOD

Algorithms
   ▲
   │
MarketSnapshot
   ▲
   │
MarketDataCache
   ▲
   │
Parser
   ▲
   │
WebSocket
```

This layering keeps networking, state management, and algorithm selection independent while preserving REST fallback through the same `MarketSnapshot` boundary.

## Current Status

- Implemented
  - [x] WebSocket client
  - [x] Parser
  - [x] Cache
  - [x] Snapshot rebuilding
  - [x] Generation tracking
  - [x] Live monitoring
  - [x] DecisionEngine

- Missing
  - [ ] Full OrderBook
  - [ ] Paper Trading
  - [ ] Risk Manager
  - [ ] Execution Engine
  - [ ] Backtesting

## Future Evolution

```text
Ticker Updates
  │
  ▼
Depth Cache
  │
  ▼
OrderBook
  │
  ▼
Risk Manager
  │
  ▼
Paper Trading
  │
  ▼
Execution Engine
  │
  ▼
Backtesting
```

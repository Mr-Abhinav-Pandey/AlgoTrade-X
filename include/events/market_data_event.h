#ifndef EVENTS_MARKET_DATA_EVENT_H
#define EVENTS_MARKET_DATA_EVENT_H

#include "event_envelope.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace events {

enum class MarketDataUpdateType {
    Unknown,
    Ticker,
    Depth,
    Trade
};

struct MarketDataLevel {
    double price = 0.0;
    double quantity = 0.0;
};

struct MarketDataUpdate {
    std::string venue;
    std::string symbol;
    MarketDataUpdateType update_type = MarketDataUpdateType::Unknown;
    std::int64_t exchange_timestamp_ms = 0;
    std::int64_t sequence_id = 0;
    double last_price = 0.0;
    double best_bid = 0.0;
    double best_ask = 0.0;
    std::vector<MarketDataLevel> bids;
    std::vector<MarketDataLevel> asks;
};

using MarketDataEvent = EventEnvelope<MarketDataUpdate>;

} // namespace events

#endif // EVENTS_MARKET_DATA_EVENT_H
#ifndef REALTIME_WEBSOCKET_UPDATE_H
#define REALTIME_WEBSOCKET_UPDATE_H

#include <string>
#include <utility>
#include <vector>

namespace realtime {

enum class BinanceUpdateType {
    UNKNOWN,
    TICKER,
    DEPTH,
    SUBSCRIPTION_RESPONSE
};

struct RawTickerUpdate {
    std::string stream;
    std::string symbol;
    double last_price = 0.0;
    double bid_price = 0.0;
    double ask_price = 0.0;
    long long event_time = 0;
};

struct RawDepthUpdate {
    std::string stream;
    std::string symbol;
    long long event_time = 0;
    long long update_id = 0;
    std::vector<std::pair<double, double>> bids;
    std::vector<std::pair<double, double>> asks;
};

struct BinanceStreamEvent {
    BinanceUpdateType type = BinanceUpdateType::UNKNOWN;
    RawTickerUpdate ticker;
    RawDepthUpdate depth;
    std::string debug_message;
};

} // namespace realtime

#endif // REALTIME_WEBSOCKET_UPDATE_H

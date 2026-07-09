#ifndef REALTIME_MARKET_DATA_ADAPTER_H
#define REALTIME_MARKET_DATA_ADAPTER_H

#include "websocket_update.h"
#include "../include/events/market_data_event.h"

namespace realtime {

class MarketDataAdapter {
public:
    static events::MarketDataUpdate to_market_data_update(const RawTickerUpdate& ticker) {
        events::MarketDataUpdate update{};
        update.venue = "binance";
        update.symbol = ticker.symbol;
        update.update_type = events::MarketDataUpdateType::Ticker;
        update.exchange_timestamp_ms = ticker.event_time;
        update.last_price = ticker.last_price;
        update.best_bid = ticker.bid_price;
        update.best_ask = ticker.ask_price;
        return update;
    }

    static RawTickerUpdate to_raw_ticker_update(const events::MarketDataUpdate& update) {
        RawTickerUpdate ticker{};
        ticker.symbol = update.symbol;
        ticker.last_price = update.last_price;
        ticker.bid_price = update.best_bid;
        ticker.ask_price = update.best_ask;
        ticker.event_time = update.exchange_timestamp_ms;
        ticker.stream = update.symbol;
        return ticker;
    }
};

} // namespace realtime

#endif // REALTIME_MARKET_DATA_ADAPTER_H

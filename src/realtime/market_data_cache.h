#ifndef REALTIME_MARKET_DATA_CACHE_H
#define REALTIME_MARKET_DATA_CACHE_H

#include "realtime_interfaces.h"
#include "websocket_update.h"
#include <shared_mutex>
#include <string>
#include <unordered_map>

namespace realtime {

class MarketDataCache : public IMarketDataCache {
public:
    MarketDataCache() = default;
    ~MarketDataCache() override = default;

    void configure(const MarketDataCacheConfig& config) override;
    void update_ticker(const RawTickerUpdate& update) override;
    void update_snapshot(const std::string& symbol, const MarketSnapshot& snapshot) override;
    bool get_latest_snapshot(const std::string& symbol, MarketSnapshot& out_snapshot) const override;
    void clear() override;

private:
    void rebuild_snapshot();

    mutable std::shared_mutex mutex_;
    MarketSnapshot snapshot_;
    std::unordered_map<std::string, RawTickerUpdate> ticker_updates_;
    MarketDataCacheConfig config_;
};

} // namespace realtime

#endif // REALTIME_MARKET_DATA_CACHE_H

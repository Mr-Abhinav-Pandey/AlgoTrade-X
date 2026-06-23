#include "market_data_cache.h"

#include <mutex>
#include <shared_mutex>

using namespace std;

namespace realtime {

namespace {

bool snapshots_equal_ignoring_generation(const MarketSnapshot& lhs, const MarketSnapshot& rhs) {
    return lhs.assembled_ms == rhs.assembled_ms
        && lhs.btc_mid == rhs.btc_mid
        && lhs.btcusdt == rhs.btcusdt
        && lhs.ethusdt == rhs.ethusdt
        && lhs.bnbusdt == rhs.bnbusdt
        && lhs.ethbtc == rhs.ethbtc
        && lhs.bnbbtc == rhs.bnbbtc
        && lhs.btcusdt_bid == rhs.btcusdt_bid
        && lhs.btcusdt_ask == rhs.btcusdt_ask
        && lhs.ethusdt_bid == rhs.ethusdt_bid
        && lhs.ethusdt_ask == rhs.ethusdt_ask
        && lhs.bnbusdt_bid == rhs.bnbusdt_bid
        && lhs.bnbusdt_ask == rhs.bnbusdt_ask
        && lhs.ethbtc_bid == rhs.ethbtc_bid
        && lhs.ethbtc_ask == rhs.ethbtc_ask
        && lhs.bnbbtc_bid == rhs.bnbbtc_bid
        && lhs.bnbbtc_ask == rhs.bnbbtc_ask
        && lhs.executable_ready == rhs.executable_ready
        && lhs.bids == rhs.bids
        && lhs.asks == rhs.asks;
}

} // namespace

void MarketDataCache::configure(const MarketDataCacheConfig& config) {
    unique_lock<shared_mutex> lock(mutex_);
    config_ = config;
}

void MarketDataCache::update_ticker(const RawTickerUpdate& update) {
    unique_lock<shared_mutex> lock(mutex_);

    if (update.symbol.empty()) {
        return;
    }

    ticker_updates_[update.symbol] = update;
}

void MarketDataCache::update_snapshot(const string& symbol, const MarketSnapshot& snapshot) {
    unique_lock<shared_mutex> lock(mutex_);
    (void)symbol;

    if (snapshots_equal_ignoring_generation(snapshot_, snapshot)) {
        return;
    }

    MarketSnapshot updated_snapshot = snapshot;
    updated_snapshot.generation = snapshot_.generation + 1;
    snapshot_ = std::move(updated_snapshot);
}

bool MarketDataCache::get_latest_snapshot(const string& symbol, MarketSnapshot& out_snapshot) const {
    shared_lock<shared_mutex> lock(mutex_);
    (void)symbol;
    out_snapshot = snapshot_;
    return snapshot_.generation > 0;
}

void MarketDataCache::clear() {
    unique_lock<shared_mutex> lock(mutex_);
    snapshot_ = MarketSnapshot{};
    ticker_updates_.clear();
}

} // namespace realtime

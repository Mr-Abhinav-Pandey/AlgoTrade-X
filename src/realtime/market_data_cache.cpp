#include "market_data_cache.h"

#include <chrono>
#include <mutex>
#include <shared_mutex>

using namespace std;

namespace realtime {

namespace {

const RawTickerUpdate* find_ticker_update(
    const unordered_map<string, RawTickerUpdate>& ticker_updates,
    const string& symbol
) {
    const auto it = ticker_updates.find(symbol);
    if (it == ticker_updates.end()) {
        return nullptr;
    }
    return &it->second;
}

long long current_time_ms() {
    return chrono::duration_cast<chrono::milliseconds>(
        chrono::system_clock::now().time_since_epoch()
    ).count();
}

bool fill_pair(
    const unordered_map<string, RawTickerUpdate>& ticker_updates,
    const string& symbol,
    double& last_price_out,
    double& bid_out,
    double& ask_out
) {
    const RawTickerUpdate* update = find_ticker_update(ticker_updates, symbol);
    if (update == nullptr) {
        return false;
    }

    last_price_out = update->last_price;
    bid_out = update->bid_price;
    ask_out = update->ask_price;
    return true;
}

bool has_valid_executable_quote(double bid, double ask) {
    return bid > 0.0 && ask > 0.0 && bid <= ask;
}

} // namespace

void MarketDataCache::configure(const MarketDataCacheConfig& config) {
    unique_lock<shared_mutex> lock(mutex_);
    config_ = config;
}

void MarketDataCache::update_ticker(const RawTickerUpdate& update) {
    if (update.symbol.empty()) {
        return;
    }

    {
        unique_lock<shared_mutex> lock(mutex_);
        ticker_updates_[update.symbol] = update;
    }

    rebuild_snapshot();
}

void MarketDataCache::update_snapshot(const string& symbol, const MarketSnapshot& snapshot) {
    unique_lock<shared_mutex> lock(mutex_);
    (void)symbol;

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

void MarketDataCache::rebuild_snapshot() {
    unique_lock<shared_mutex> lock(mutex_);

    MarketSnapshot rebuilt_snapshot;
    rebuilt_snapshot.assembled_ms = current_time_ms();
    rebuilt_snapshot.generation = snapshot_.generation + 1;

    const bool has_btcusdt = fill_pair(
        ticker_updates_, "BTCUSDT", rebuilt_snapshot.btcusdt, rebuilt_snapshot.btcusdt_bid, rebuilt_snapshot.btcusdt_ask
    );
    const bool has_ethusdt = fill_pair(
        ticker_updates_, "ETHUSDT", rebuilt_snapshot.ethusdt, rebuilt_snapshot.ethusdt_bid, rebuilt_snapshot.ethusdt_ask
    );
    const bool has_bnbusdt = fill_pair(
        ticker_updates_, "BNBUSDT", rebuilt_snapshot.bnbusdt, rebuilt_snapshot.bnbusdt_bid, rebuilt_snapshot.bnbusdt_ask
    );
    const bool has_ethbtc = fill_pair(
        ticker_updates_, "ETHBTC", rebuilt_snapshot.ethbtc, rebuilt_snapshot.ethbtc_bid, rebuilt_snapshot.ethbtc_ask
    );
    const bool has_bnbbtc = fill_pair(
        ticker_updates_, "BNBBTC", rebuilt_snapshot.bnbbtc, rebuilt_snapshot.bnbbtc_bid, rebuilt_snapshot.bnbbtc_ask
    );

    rebuilt_snapshot.btc_mid = rebuilt_snapshot.btcusdt;

    rebuilt_snapshot.executable_ready =
        has_btcusdt && has_ethusdt && has_bnbusdt && has_ethbtc && has_bnbbtc
        && has_valid_executable_quote(rebuilt_snapshot.btcusdt_bid, rebuilt_snapshot.btcusdt_ask)
        && has_valid_executable_quote(rebuilt_snapshot.ethusdt_bid, rebuilt_snapshot.ethusdt_ask)
        && has_valid_executable_quote(rebuilt_snapshot.bnbusdt_bid, rebuilt_snapshot.bnbusdt_ask)
        && has_valid_executable_quote(rebuilt_snapshot.ethbtc_bid, rebuilt_snapshot.ethbtc_ask)
        && has_valid_executable_quote(rebuilt_snapshot.bnbbtc_bid, rebuilt_snapshot.bnbbtc_ask);

    snapshot_ = std::move(rebuilt_snapshot);
}

} // namespace realtime

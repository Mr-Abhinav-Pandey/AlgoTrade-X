#include "binance_stream_parser.h"
#include <nlohmann/json.hpp>

using namespace std;

namespace realtime {

using json = nlohmann::json;

BinanceStreamEvent BinanceStreamParser::parse(const string& raw_message) const {
    BinanceStreamEvent out;
    if (raw_message.empty()) {
        out.debug_message = "empty message";
        return out;
    }

    try {
        auto doc = json::parse(raw_message);
        if (!doc.is_object()) {
            out.debug_message = "parsed JSON is not an object";
            return out;
        }

        string outer_stream;
        if (doc.contains("stream") && doc["stream"].is_string()) {
            outer_stream = doc["stream"].get<string>();
        }
        if (doc.contains("data") && doc["data"].is_object()) {
            doc = doc["data"];
        }

        if (doc.contains("e") && doc["e"].is_string()) {
            string event = doc["e"].get<string>();
            if (event == "bookTicker" || event == "24hrTicker") {
                out.type = BinanceUpdateType::TICKER;
                out.ticker.stream = doc.value("s", outer_stream);
                out.ticker.symbol = out.ticker.stream;
                auto get_double = [&](const char* key) -> double {
                    if (!doc.contains(key)) return 0.0;
                    const auto& v = doc[key];
                    if (v.is_number()) return v.get<double>();
                    if (v.is_string()) {
                        try {
                            return stod(v.get<string>());
                        } catch (...) {
                            return 0.0;
                        }
                    }
                    return 0.0;
                };
                auto get_long_long = [&](const char* key) -> long long {
                    if (!doc.contains(key)) return 0LL;
                    const auto& v = doc[key];
                    if (v.is_number_integer()) return v.get<long long>();
                    if (v.is_number()) return static_cast<long long>(v.get<double>());
                    if (v.is_string()) {
                        try {
                            return stoll(v.get<string>());
                        } catch (...) {
                            return 0LL;
                        }
                    }
                    return 0LL;
                };

                out.ticker.bid_price = get_double("b");
                out.ticker.ask_price = get_double("a");
                out.ticker.last_price = get_double("c");
                out.ticker.event_time = get_long_long("E");
                return out;
            }
            if (event == "depthUpdate") {
                out.type = BinanceUpdateType::DEPTH;
                out.depth.stream = doc.value("s", outer_stream);
                out.depth.symbol = out.depth.stream;
                out.depth.update_id = doc.value("u", 0LL);
                out.depth.event_time = doc.value("E", 0LL);

                if (doc.contains("b")) {
                    for (const auto& entry : doc["b"]) {
                        if (entry.is_array() && entry.size() >= 2) {
                            out.depth.bids.emplace_back(stod(entry[0].get<string>()), stod(entry[1].get<string>()));
                        }
                    }
                }
                if (doc.contains("a")) {
                    for (const auto& entry : doc["a"]) {
                        if (entry.is_array() && entry.size() >= 2) {
                            out.depth.asks.emplace_back(stod(entry[0].get<string>()), stod(entry[1].get<string>()));
                        }
                    }
                }
                return out;
            }
        }

        if (doc.contains("result")) {
            out.type = BinanceUpdateType::SUBSCRIPTION_RESPONSE;
            out.debug_message = raw_message;
            return out;
        }

        out.debug_message = "unrecognized event type";
    } catch (const exception& ex) {
        out.debug_message = string("JSON parse failed: ") + ex.what();
    }
    return out;
}

} // namespace realtime

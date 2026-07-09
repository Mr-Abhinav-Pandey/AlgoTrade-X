#ifndef EVENTS_MARKET_DATA_PUBLISHER_H
#define EVENTS_MARKET_DATA_PUBLISHER_H

#include "event_bus.h"
#include "event_metadata.h"
#include "market_data_event.h"

#include <chrono>

namespace events {

class MarketDataPublisher {
public:
    explicit MarketDataPublisher(EventBus& event_bus) noexcept
        : event_bus_(event_bus) {}

    void publish(const MarketDataUpdate& update) const {
        EventMetadata metadata{};
        metadata.timestamp = std::chrono::system_clock::now();

        MarketDataEvent event{metadata, update};
        event_bus_.publish(event);
    }

private:
    EventBus& event_bus_;
};

} // namespace events

#endif // EVENTS_MARKET_DATA_PUBLISHER_H
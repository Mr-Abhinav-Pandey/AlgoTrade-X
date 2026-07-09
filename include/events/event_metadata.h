#ifndef EVENTS_EVENT_METADATA_H
#define EVENTS_EVENT_METADATA_H

#include <chrono>

namespace events {

struct EventMetadata {
    std::chrono::system_clock::time_point timestamp{};
};

} // namespace events

#endif // EVENTS_EVENT_METADATA_H
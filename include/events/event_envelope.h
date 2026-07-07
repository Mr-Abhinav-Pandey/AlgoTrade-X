#ifndef EVENTS_EVENT_ENVELOPE_H
#define EVENTS_EVENT_ENVELOPE_H

#include "event_metadata.h"

#include <utility>

namespace events {

template <typename T>
struct EventEnvelope {
    EventMetadata metadata;
    T payload;

    EventEnvelope(EventMetadata metadata_in, T payload_in)
        : metadata(std::move(metadata_in)), payload(std::move(payload_in)) {}
};

} // namespace events

#endif // EVENTS_EVENT_ENVELOPE_H
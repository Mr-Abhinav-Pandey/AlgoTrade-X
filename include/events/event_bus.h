#ifndef EVENTS_EVENT_BUS_H
#define EVENTS_EVENT_BUS_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>

namespace events {

using HandlerId = std::uint64_t;

namespace detail {

struct HandlerConcept {
    virtual ~HandlerConcept() = default;
    virtual void invoke(const void* event) const = 0;
};

template <typename EventType, typename HandlerType>
class HandlerModel final : public HandlerConcept {
public:
    explicit HandlerModel(HandlerType handler_in)
        : handler_(std::move(handler_in)) {}

    void invoke(const void* event) const override {
        handler_(*static_cast<const EventType*>(event));
    }

private:
    HandlerType handler_;
};

class EventBusState {
public:
    HandlerId add_handler(std::type_index event_type, std::shared_ptr<HandlerConcept> handler) {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        const HandlerId id = next_id_++;
        handlers_[event_type].emplace(id, std::move(handler));
        return id;
    }

    void remove_handler(std::type_index event_type, HandlerId id) noexcept {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        const auto type_it = handlers_.find(event_type);
        if (type_it == handlers_.end()) {
            return;
        }

        type_it->second.erase(id);
        if (type_it->second.empty()) {
            handlers_.erase(type_it);
        }
    }

    void dispatch(std::type_index event_type, const void* event) const {
        std::vector<std::shared_ptr<HandlerConcept>> handlers_copy;

        {
            std::shared_lock<std::shared_mutex> lock(mutex_);
            const auto type_it = handlers_.find(event_type);
            if (type_it == handlers_.end()) {
                return;
            }

            handlers_copy.reserve(type_it->second.size());
            for (const auto& entry : type_it->second) {
                handlers_copy.push_back(entry.second);
            }
        }

        for (const auto& handler : handlers_copy) {
            handler->invoke(event);
        }
    }

private:
    mutable std::shared_mutex mutex_;
    HandlerId next_id_ = 1;
    std::unordered_map<std::type_index, std::unordered_map<HandlerId, std::shared_ptr<HandlerConcept>>> handlers_;
};

} // namespace detail

class EventBus {
public:
    /// RAII handle for a single subscription.
    class Subscription {
    public:
        Subscription() noexcept = default;
        Subscription(const Subscription&) = delete;
        Subscription& operator=(const Subscription&) = delete;
        Subscription(Subscription&& other) noexcept;
        Subscription& operator=(Subscription&& other) noexcept;
        ~Subscription();

        /// Returns true while the subscription is still active.
        explicit operator bool() const noexcept {
            return id_ != 0 && !state_.expired();
        }

        /// Manually releases the subscription before destruction.
        void reset() noexcept;

    private:
        friend class EventBus;

        Subscription(std::weak_ptr<detail::EventBusState> state, std::type_index event_type, HandlerId id) noexcept;
        void release() noexcept;

        std::weak_ptr<detail::EventBusState> state_;
        std::type_index event_type_{typeid(void)};
        HandlerId id_ = 0;
    };

    /// Creates an in-memory publish/subscribe bus.
    EventBus();
    ~EventBus() = default;

    EventBus(const EventBus&) = delete;
    EventBus& operator=(const EventBus&) = delete;
    EventBus(EventBus&&) noexcept = default;
    EventBus& operator=(EventBus&&) noexcept = default;

    /// Subscribes a handler for Event and returns an RAII subscription token.
    template <typename Event, typename Handler>
    Subscription subscribe(Handler&& handler) {
        using EventType = std::decay_t<Event>;
        using HandlerType = std::decay_t<Handler>;

        static_assert(std::is_invocable_v<HandlerType&, const EventType&>,
                      "EventBus handler must be callable with const Event&");

        auto handler_model = std::make_shared<detail::HandlerModel<EventType, HandlerType>>(std::forward<Handler>(handler));
        const std::type_index event_type(typeid(EventType));
        const HandlerId id = state_->add_handler(event_type, std::move(handler_model));
        return Subscription{state_, event_type, id};
    }

    /// Publishes an event instance to all current subscribers.
    template <typename Event>
    void publish(Event&& event) const {
        using EventType = std::decay_t<Event>;
        const EventType& event_ref = event;
        state_->dispatch(std::type_index(typeid(EventType)), &event_ref);
    }

private:
    std::shared_ptr<detail::EventBusState> state_;
};

inline EventBus::Subscription::Subscription(std::weak_ptr<detail::EventBusState> state, std::type_index event_type, HandlerId id) noexcept
    : state_(std::move(state)), event_type_(event_type), id_(id) {}

inline EventBus::Subscription::Subscription(Subscription&& other) noexcept
    : state_(std::move(other.state_)), event_type_(other.event_type_), id_(other.id_) {
    other.id_ = 0;
    other.event_type_ = std::type_index(typeid(void));
}

inline EventBus::Subscription& EventBus::Subscription::operator=(Subscription&& other) noexcept {
    if (this != &other) {
        release();
        state_ = std::move(other.state_);
        event_type_ = other.event_type_;
        id_ = other.id_;
        other.id_ = 0;
        other.event_type_ = std::type_index(typeid(void));
    }
    return *this;
}

inline EventBus::Subscription::~Subscription() {
    release();
}

inline void EventBus::Subscription::reset() noexcept {
    release();
}

inline void EventBus::Subscription::release() noexcept {
    if (id_ == 0) {
        return;
    }

    if (auto state = state_.lock()) {
        state->remove_handler(event_type_, id_);
    }

    state_.reset();
    event_type_ = std::type_index(typeid(void));
    id_ = 0;
}

inline EventBus::EventBus()
    : state_(std::make_shared<detail::EventBusState>()) {}

} // namespace events

#endif // EVENTS_EVENT_BUS_H
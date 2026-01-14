#ifndef EVENTD
#define EVENTD

#include <functional>
#include <unordered_map>
#include "Event.hpp"

class HandleWrapperBase;

class EventDispatcher {

    using CallbackType = std::function<void(const Event&, HandleWrapperBase&)>;

public:
    
    static EventDispatcher& getInstance() {
        static EventDispatcher instance;
        return instance;
    }

    inline void on(HandleWrapperBase* handle, CallbackType callback) noexcept {
        callbacks.emplace(handle, std::move(callback));
    }

    inline void dispatch(const Event& event, HandleWrapperBase& handle) const noexcept {
        auto it = callbacks.find(&handle);
        if (it != callbacks.end()) {
            it->second(event, handle);
        }
    }

    void remove(HandleWrapperBase* handle) noexcept {
        callbacks.erase(handle);
    }

private:

    EventDispatcher() {
        callbacks.reserve(64);
    }
    std::unordered_map<HandleWrapperBase*, CallbackType> callbacks;
};

#endif
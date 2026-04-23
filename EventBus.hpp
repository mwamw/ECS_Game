#pragma once
#include <functional>
#include "Event.h"
using EventCallback = std::function<void(void*)>;
class EventBus {
public:
    // 订阅事件
    void subscribe(EventType type, EventCallback callback) {
        listeners[type].push_back(callback);
    }
    
    // 发布事件
    void publish(EventType type, void* data = nullptr) {
        auto it = listeners.find(type);
        if (it != listeners.end()) {
            for (auto& callback : it->second) {
                callback(data);
            }
        }
    }

private:
    std::unordered_map<EventType, std::vector<EventCallback>> listeners;
};

// 全局事件总线实例
inline EventBus& getEventBus() {
    static EventBus instance;
    return instance;
}
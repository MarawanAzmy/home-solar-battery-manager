#include "MessageBus.h"

#include <exception>
#include <iostream>
#include <utility>

void MessageBus::subscribe(const std::string& topicPrefix, Handler handler) {
    subscriptions_.push_back({topicPrefix, std::move(handler)});
}

void MessageBus::publish(const std::string& topic, double value) {
    const auto subscriptions = subscriptions_;   // a copy: a handler may subscribe while we loop
    for (const auto& sub : subscriptions) {
        if (topic.rfind(sub.prefix, 0) == 0) {   // does the topic start with the prefix?
            try {
                sub.handler(topic, value);
            } catch (const std::exception& e) {   // one broken listener must not stop the others
                std::cerr << "bus: a listener failed on " << topic << ": " << e.what() << '\n';
            }
        }
    }
}

#pragma once

#include <functional>
#include <string>
#include <vector>

// The internal bus: works like MQTT, but inside one program.
// Modules publish and subscribe; they never call each other directly.
class MessageBus {
public:
    using Handler = std::function<void(const std::string& topic, double value)>;

    // "measurement/" receives "measurement/pv", "measurement/house", ...
    void subscribe(const std::string& topicPrefix, Handler handler);

    // Calls every handler whose prefix matches the topic
    void publish(const std::string& topic, double value);

private:
    struct Subscription {
        std::string prefix;
        Handler handler;
    };
    std::vector<Subscription> subscriptions_;
};

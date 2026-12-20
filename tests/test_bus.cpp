#include <stdexcept>
#include <string>
#include <vector>

#include "MessageBus.h"
#include "check.h"

static void subscriberGetsMatchingTopic() {
    MessageBus bus;
    std::string gotTopic;
    double gotValue = 0;
    bus.subscribe("measurement/", [&](const std::string& t, double v) { gotTopic = t; gotValue = v; });

    bus.publish("measurement/pv", 4500);

    CHECK(gotTopic == "measurement/pv");
    CHECK(near(gotValue, 4500));
}

static void otherTopicsAreIgnored() {
    MessageBus bus;
    int calls = 0;
    bus.subscribe("measurement/", [&](const std::string&, double) { ++calls; });

    bus.publish("control/setpoint", 300);   // different prefix

    CHECK(calls == 0);
}

static void everySubscriberIsTold() {
    MessageBus bus;
    int calls = 0;
    bus.subscribe("measurement/", [&](const std::string&, double) { ++calls; });
    bus.subscribe("measurement/", [&](const std::string&, double) { ++calls; });

    bus.publish("measurement/house", 800);

    CHECK(calls == 2);   // the sender doesn't know or care how many listen
}

static void brokenListenerDoesNotStopTheOthers() {
    MessageBus bus;
    int calls = 0;
    bus.subscribe("measurement/", [](const std::string&, double) { throw std::runtime_error("disk full"); });
    bus.subscribe("measurement/", [&](const std::string&, double) { ++calls; });

    bus.publish("measurement/pv", 1000);   // must not throw

    CHECK(calls == 1);   // the healthy listener still got it
}

int main() {
    subscriberGetsMatchingTopic();
    otherTopicsAreIgnored();
    everySubscriberIsTold();
    brokenListenerDoesNotStopTheOthers();
    return report();
}

#include <map>
#include <string>

#include "FakeMeter.h"
#include "MonitoringModule.h"
#include "MessageBus.h"
#include "check.h"

static void publishesEveryMeter() {
    MessageBus bus;
    std::map<std::string, double> received;                  // topic -> value
    bus.subscribe("", [&](const std::string& t, double v) { received[t] = v; });   // "" = every topic

    FakeMeter pv("pv"), house("house"), soc("soc");
    pv.value = 4500;
    house.value = 800;
    soc.value = 50;
    MonitoringModule monitoring({&pv, &house, &soc}, bus);

    monitoring.onTimer();

    CHECK(received.size() == 3);
    CHECK(near(received["measurement/pv"], 4500));
    CHECK(near(received["measurement/house"], 800));
    CHECK(near(received["measurement/soc"], 50));
}

static void brokenMeterDoesNotStopTheOthers() {
    MessageBus bus;
    std::map<std::string, double> received;
    bus.subscribe("", [&](const std::string& t, double v) { received[t] = v; });

    FakeMeter pv("pv"), house("house"), soc("soc");
    pv.value = std::nullopt;                                 // broken
    house.value = 800;
    soc.value = 50;
    MonitoringModule monitoring({&pv, &house, &soc}, bus);

    monitoring.onTimer();

    CHECK(received.count("error/measurement/pv") == 1);      // the error is reported
    CHECK(received.count("measurement/pv") == 0);            // no fake value for pv
    CHECK(received.count("measurement/house") == 1);         // the others still run
    CHECK(received.count("measurement/soc") == 1);
}

int main() {
    publishesEveryMeter();
    brokenMeterDoesNotStopTheOthers();
    return report();
}

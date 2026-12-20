#pragma once

#include <optional>
#include <string>

#include "MessageBus.h"

// Listens to the measurements and decides how much power the battery should
// charge (+) or discharge (-), for example "put 3 kW into the battery".
// The rule is a simple made-up example, kept small on purpose.
class EnergyController {
public:
    explicit EnergyController(MessageBus& bus);   // subscribes to the measurement topics

    void onTimer();   // every second: decide and publish the setpoint

    // A pure function (no bus, no memory): the easiest thing to unit-test.
    static double decideSetpointW(double pvW, double houseW, double socPercent);
    static constexpr double kMaxInverterW = 3000.0;

private:
    void remember(const std::string& meterName, std::optional<double> value);

    MessageBus& bus_;
    std::optional<double> pvW_;          // solar production
    std::optional<double> houseW_;       // house consumption
    std::optional<double> socPercent_;   // battery state of charge
};

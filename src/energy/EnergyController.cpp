#include "EnergyController.h"

#include <algorithm>

#include "Topics.h"

EnergyController::EnergyController(MessageBus& bus) : bus_(bus) {
    // A new reading: remember it. ("measurement/pv" -> "pv")
    bus_.subscribe(topics::kMeasurement, [this](const std::string& topic, double value) {
        remember(topic.substr(topics::kMeasurement.size()), value);
    });
    // A broken meter: forget its old value, so we never decide on old data.
    bus_.subscribe(topics::kMeterError, [this](const std::string& topic, double) {
        remember(topic.substr(topics::kMeterError.size()), std::nullopt);
    });
}

void EnergyController::remember(const std::string& meterName, std::optional<double> value) {
    if (meterName == "pv") pvW_ = value;
    else if (meterName == "house") houseW_ = value;
    else if (meterName == "soc") socPercent_ = value;
    // any other meter: not our business
}

void EnergyController::onTimer() {
    // Missing data: publish the safe setpoint (0 W) instead of guessing.
    const bool haveAll = pvW_ && houseW_ && socPercent_;
    const double setpointW = haveAll ? decideSetpointW(*pvW_, *houseW_, *socPercent_) : 0.0;
    bus_.publish(topics::kSetpoint, setpointW);
}

double EnergyController::decideSetpointW(double pvW, double houseW, double socPercent) {
    const double surplusW = pvW - houseW;   // > 0: extra solar power; < 0: the house needs more

    if (surplusW > 0 && socPercent >= 100.0) return 0.0;   // battery full: cannot charge
    if (surplusW < 0 && socPercent <= 5.0) return 0.0;     // battery empty: cannot discharge

    return std::clamp(surplusW, -kMaxInverterW, kMaxInverterW);   // the inverter's limit
}

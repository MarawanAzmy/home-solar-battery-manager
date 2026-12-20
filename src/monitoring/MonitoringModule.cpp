#include "MonitoringModule.h"

#include <utility>

#include "Topics.h"

MonitoringModule::MonitoringModule(std::vector<IMeter*> meters, MessageBus& bus)
    : meters_(std::move(meters)), bus_(bus) {}

void MonitoringModule::onTimer() {
    for (IMeter* meter : meters_) {
        publish(meter->name(), meter->read());   // a broken meter never stops the others
    }
}

void MonitoringModule::publish(const std::string& meterName, std::optional<double> value) {
    if (!value) {
        bus_.publish(topics::kMeterError + meterName, 1.0);   // report it, no made-up value
        return;
    }
    bus_.publish(topics::kMeasurement + meterName, *value);
}

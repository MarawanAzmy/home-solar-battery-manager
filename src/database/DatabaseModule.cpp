#include "DatabaseModule.h"

#include "Topics.h"

DatabaseModule::DatabaseModule(MessageBus& bus, Database& db) : db_(db) {
    const auto store = [this](const std::string& topic, double value) {
        db_.insertReading(topic, value);
    };
    bus.subscribe(topics::kMeasurement, store);   // the readings
    bus.subscribe(topics::kControl, store);       // the decisions
    bus.subscribe(topics::kError, store);         // the errors, for support
}

std::optional<double> DatabaseModule::latest(const std::string& topic) const {
    return db_.latest(topic);
}

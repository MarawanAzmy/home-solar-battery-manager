#pragma once

#include <optional>
#include <string>
#include <vector>

#include "IMeter.h"
#include "MessageBus.h"

// Reads every meter and publishes each value on the bus.
// One job only: it knows nothing about energy decisions or the database.
class MonitoringModule {
public:
    // Dependency injection: real or fake meters, and the bus, are passed in.
    MonitoringModule(std::vector<IMeter*> meters, MessageBus& bus);

    void onTimer();   // read every meter + publish (single-threaded demo)

    // Publish one reading: a value, or an error if it is empty.
    // Also used by the live loop for readings that come from the reader thread.
    void publish(const std::string& meterName, std::optional<double> value);

private:
    std::vector<IMeter*> meters_;   // used, not owned: App owns the meters
    MessageBus& bus_;
};

#pragma once

#include <optional>
#include <string>

// The hardware interface (HAL): anything that can give a measurement.
// Real meters (Modbus, serial, ...) and fake meters both implement it,
// so the monitoring module never knows which one it talks to.
class IMeter {
public:
    virtual ~IMeter() = default;
    virtual std::string name() const = 0;       // used in the topic: "measurement/<name>"
    virtual std::optional<double> read() = 0;   // empty = the meter could not be read
};

#pragma once

#include <string>

// All topic names in one place: adapt them here, and a typo becomes a build error.
namespace topics {
inline const std::string kMeasurement = "measurement/";            // + meter name: "measurement/pv"
inline const std::string kMeterError = "error/measurement/";       // + meter name: "error/measurement/pv"
inline const std::string kControl = "control/";                    // decisions
inline const std::string kError = "error/";                        // every error
inline const std::string kSetpoint = "control/inverter_setpoint_w";
}  // namespace topics

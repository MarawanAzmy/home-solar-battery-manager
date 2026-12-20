#include <optional>
#include <string>

#include "EnergyController.h"
#include "MessageBus.h"
#include "check.h"

// --- 1. The pure rule: no bus needed ---------------------------------------

static void surplusChargesTheBattery() {
    CHECK(near(EnergyController::decideSetpointW(1500, 1000, 50), 500));
}

static void chargingIsLimitedByTheInverter() {
    CHECK(near(EnergyController::decideSetpointW(9000, 500, 50), EnergyController::kMaxInverterW));
}

static void deficitDischargesTheBattery() {
    CHECK(near(EnergyController::decideSetpointW(300, 2200, 80), -1900));
}

static void fullBatteryDoesNotCharge() {
    CHECK(near(EnergyController::decideSetpointW(5000, 700, 100), 0));
}

static void emptyBatteryDoesNotDischarge() {
    CHECK(near(EnergyController::decideSetpointW(0, 2000, 5), 0));
}

// --- 2. On the bus: what EnergyController publishes --------------------------

// Listens for the setpoint, so the tests can check it.
static void listenToSetpoint(MessageBus& bus, std::optional<double>& setpoint) {
    bus.subscribe("control/", [&setpoint](const std::string&, double v) { setpoint = v; });
}

static void missingDataGivesSafeSetpoint() {
    MessageBus bus;
    std::optional<double> setpoint;
    listenToSetpoint(bus, setpoint);
    EnergyController energy(bus);

    bus.publish("measurement/pv", 4000);   // house and soc still unknown
    energy.onTimer();

    CHECK(setpoint && near(*setpoint, 0));
}

static void decidesOnceAllDataArrived() {
    MessageBus bus;
    std::optional<double> setpoint;
    listenToSetpoint(bus, setpoint);
    EnergyController energy(bus);

    bus.publish("measurement/pv", 2000);
    bus.publish("measurement/house", 500);
    bus.publish("measurement/soc", 50);
    energy.onTimer();

    CHECK(setpoint && near(*setpoint, 1500));
}

static void meterErrorForgetsTheOldValue() {
    MessageBus bus;
    std::optional<double> setpoint;
    listenToSetpoint(bus, setpoint);
    EnergyController energy(bus);

    bus.publish("measurement/pv", 2000);
    bus.publish("measurement/house", 500);
    bus.publish("measurement/soc", 50);
    bus.publish("error/measurement/pv", 1);   // pv breaks: its old 2000 must not be used
    energy.onTimer();

    CHECK(setpoint && near(*setpoint, 0));
}

int main() {
    surplusChargesTheBattery();
    chargingIsLimitedByTheInverter();
    deficitDischargesTheBattery();
    fullBatteryDoesNotCharge();
    emptyBatteryDoesNotDischarge();
    missingDataGivesSafeSetpoint();
    decidesOnceAllDataArrived();
    meterErrorForgetsTheOldValue();
    return report();
}

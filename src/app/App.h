#pragma once

#include <string>

#include "DatabaseModule.h"
#include "Database.h"
#include "EnergyController.h"
#include "FakeMeter.h"
#include "MessageBus.h"
#include "MonitoringModule.h"

// The owner (composition root): creates every part and wires them, in its constructor.
// main() only creates an App and runs it.
class App {
public:
    explicit App(const std::string& dbPath);

    App(const App&) = delete;              // the members point at each other: never copy
    App& operator=(const App&) = delete;

    void runDemoDay();                     // 6 moments of a day, then a summary
    void runLive(int seconds);             // 2 threads: a reader thread + this 1-second loop

private:
    void printToScreen();                  // one more listener: prints decisions and errors

    // Order matters: members are created top to bottom and destroyed bottom to top,
    // so the bus is created first and outlives every module that uses it.
    MessageBus bus_;
    Database db_;
    FakeMeter pv_;
    FakeMeter house_;
    FakeMeter soc_;
    MonitoringModule monitoring_;
    EnergyController energy_;
    DatabaseModule database_;
};

#include "App.h"

#include <chrono>
#include <cmath>
#include <iostream>
#include <optional>
#include <thread>

#include "MeterReader.h"
#include "ReadingQueue.h"
#include "Topics.h"

App::App(const std::string& dbPath)
    : db_(dbPath),
      pv_("pv"),
      house_("house"),
      soc_("soc"),
      monitoring_({&pv_, &house_, &soc_}, bus_),   // dependency injection
      energy_(bus_),
      database_(bus_, db_) {
    printToScreen();
}

void App::printToScreen() {
    bus_.subscribe(topics::kControl, [](const std::string& topic, double value) {
        std::cout << "    -> " << topic << " = " << std::lround(value) << " W\n";
    });
    bus_.subscribe(topics::kError, [](const std::string& topic, double) {
        std::cout << "    ERROR: " << topic << '\n';
    });
}

void App::runDemoDay() {
    // Each moment is one tick (no real 1-second wait: KISS).
    struct Moment {
        const char* label;
        double pvW;
        double houseW;
        double socPercent;
        bool pvBroken;
    };
    const Moment day[] = {
        {"06:00 dark morning", 0, 400, 50, false},
        {"10:00 sunny", 4500, 800, 60, false},
        {"12:00 a little sun", 1500, 1000, 70, false},
        {"15:00 battery full", 5000, 700, 100, false},
        {"19:00 evening", 300, 2200, 80, false},
        {"20:00 PV meter fails", 0, 1800, 78, true},
    };

    for (const Moment& m : day) {
        std::cout << m.label << ": PV " << std::lround(m.pvW) << " W, house " << std::lround(m.houseW)
                  << " W, battery " << std::lround(m.socPercent) << "%\n";
        pv_.value = m.pvBroken ? std::nullopt : std::optional<double>(m.pvW);
        house_.value = m.houseW;
        soc_.value = m.socPercent;

        monitoring_.onTimer();   // 1. read the meters, publish the readings
        energy_.onTimer();        // 2. decide, publish the setpoint (the database module stores it all)
    }

    // Query the stored data through the database module
    std::cout << "\nRows stored by the database module: " << db_.count() << '\n';
    std::cout << "Last setpoint, asked from the database module: "
              << std::lround(database_.latest(topics::kSetpoint).value_or(0.0)) << " W\n";
}

void App::runLive(int seconds) {
    // Set the meters BEFORE the reader thread starts: after that, only the reader touches them.
    pv_.value = 3000;
    house_.value = 1000;
    soc_.value = 60;

    ReadingQueue queue;                                    // shared: reader pushes, main takes
    MeterReader reader({&pv_, &house_, &soc_}, queue);     // the reader thread starts here

    for (int second = 1; second <= seconds; ++second) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        const std::vector<Reading> readings = queue.takeAll();
        std::cout << "second " << second << ": " << readings.size() << " readings from the reader thread\n";

        for (const Reading& r : readings) {
            monitoring_.publish(r.meterName, r.value);     // main thread: publish
        }
        energy_.onTimer();                                 // main thread: decide
    }
}   // reader's destructor: stop + join (RAII)

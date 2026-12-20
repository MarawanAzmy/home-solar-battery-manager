#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

#include "App.h"

// main() only creates the App and runs it. The wiring lives in App (the composition root).
// Everything runs in one process. To isolate failures, each module could become its own
// service talking over MQTT (see README: Key decisions).
//   ./home_solar_battery_manager          a simulated day (single thread)
//   ./home_solar_battery_manager --live   5 seconds with 2 threads (a reader thread + the main loop)
int main(int argc, char* argv[]) {
    try {
        std::filesystem::remove("home-solar-battery-manager.db");   // demo: start fresh on every run
        App app("home-solar-battery-manager.db");       // open it afterwards with:  sqlite3 home-solar-battery-manager.db

        if (argc > 1 && std::string(argv[1]) == "--live") {
            app.runLive(5);
        } else {
            app.runDemoDay();
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Fatal: " << e.what() << '\n';   // fail loudly, but cleanly
        return 1;
    }
}

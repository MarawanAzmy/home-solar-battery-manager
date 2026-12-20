cmake_minimum_required(VERSION 3.16)
project(HomeSolarBatteryManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic)
enable_testing()

# --- Module: bus (the message bus, like MQTT inside one program) ---
add_library(bus src/bus/MessageBus.cpp)
target_include_directories(bus PUBLIC src/bus)

add_executable(test_bus tests/test_bus.cpp)
target_include_directories(test_bus PRIVATE tests)
target_link_libraries(test_bus PRIVATE bus)
add_test(NAME bus COMMAND test_bus)

# --- Module: monitoring (reads the meters, publishes the values) ---
find_package(Threads REQUIRED)
add_library(monitoring
    src/monitoring/MonitoringModule.cpp
    src/monitoring/ReadingQueue.cpp     # the thread-safe queue between the 2 threads
    src/monitoring/MeterReader.cpp)     # the reader thread
target_include_directories(monitoring PUBLIC src/monitoring)
target_link_libraries(monitoring PUBLIC bus Threads::Threads)

add_executable(test_monitoring tests/test_monitoring.cpp)
target_include_directories(test_monitoring PRIVATE tests)
target_link_libraries(test_monitoring PRIVATE monitoring)
add_test(NAME monitoring COMMAND test_monitoring)

add_executable(test_threads tests/test_threads.cpp)
target_include_directories(test_threads PRIVATE tests)
target_link_libraries(test_threads PRIVATE monitoring)
add_test(NAME threads COMMAND test_threads)

# --- Module: energy (decides the battery setpoint) ---
add_library(energy src/energy/EnergyController.cpp)
target_include_directories(energy PUBLIC src/energy)
target_link_libraries(energy PUBLIC bus)

add_executable(test_energy tests/test_energy.cpp)
target_include_directories(test_energy PRIVATE tests)
target_link_libraries(test_energy PRIVATE energy)
add_test(NAME energy COMMAND test_energy)

# --- Module: database (stores every message in SQLite) ---
find_package(SQLite3 REQUIRED)
add_library(database src/database/Database.cpp src/database/DatabaseModule.cpp)
target_include_directories(database PUBLIC src/database)
target_link_libraries(database PUBLIC bus SQLite::SQLite3)

add_executable(test_database tests/test_database.cpp)
target_include_directories(test_database PRIVATE tests)
target_link_libraries(test_database PRIVATE database)
add_test(NAME database COMMAND test_database)

# --- The app: App wires every module (composition root); main.cpp only runs it ---
add_library(app src/app/App.cpp)
target_include_directories(app PUBLIC src/app)
target_link_libraries(app PUBLIC monitoring energy database)

add_executable(home_solar_battery_manager src/main.cpp)
target_link_libraries(home_solar_battery_manager PRIVATE app)

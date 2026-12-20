# home-solar-battery-manager

[![CI](https://github.com/MarawanAzmy/home-solar-battery-manager/actions/workflows/ci.yml/badge.svg)](https://github.com/MarawanAzmy/home-solar-battery-manager/actions/workflows/ci.yml)

**Architecture:** Layered · Event-driven (publish–subscribe bus) · Modular monolith · Hardware abstraction layer (dependency inversion) ([architecture and design patterns explained below](#design))\
**Patterns:** Dependency injection · Composition root · Observer · Producer–consumer · Thread confinement · RAII\
**Stack:** Modern C++17 · Multithreading (`std::thread`, `std::mutex`, `std::atomic`) · CMake · SQLite · GitHub Actions CI · Fakes for hardware-free tests\
**Engineering:** Requirements traced to code and tests · 18 unit tests · Decisions written down with their cost · Fail-safe defaults · Fault isolation · ThreadSanitizer-clean

A small C++17 controller for a home solar battery. Every second it reads three meters (solar, house, battery), decides how much power the battery should charge or discharge, and stores every reading, decision and error in SQLite. When data is missing or a meter fails, it does the safe thing: **0 W, never a guess.**

| At a glance | |
| --- | --- |
| Code | ~590 lines of C++ in 5 modules, ~300 lines of tests |
| Tests | 18 tests in 5 programs (CTest), no hardware needed, run in well under a second |
| Build | CMake, one library per module, `-Wall -Wextra -Wpedantic`: 0 warnings |
| Threads | `--live` mode: a reader thread + the main loop. ThreadSanitizer: 0 reports |
| CI | GitHub Actions on every push: build with warnings as errors, all tests, a ThreadSanitizer run |
| Dependencies | the C++ standard library and SQLite. Nothing else |

Small on purpose: the energy rule is a simple made-up example. The point is the engineering around it.
A personal project, independent of any employer: it contains no employer code.

[Requirements](#requirements) · [Design](#design) · [Decisions](#key-decisions) · [Failures](#failure-handling) · [Threads](#threads) · [Build, run, test](#build-run-test) · [Limitations](#known-limitations-and-next-steps)

![Architecture: layers, modules, threads, and the requirement each part covers](docs/architecture.svg)

## Start here: a 5-minute code tour

| File | What to look for |
| --- | --- |
| [`src/energy/EnergyController.cpp`](src/energy/EnergyController.cpp) | The decision is a pure function (`decideSetpointW`), so it is tested without a bus or a clock. Missing data gives 0 W. |
| [`src/bus/MessageBus.cpp`](src/bus/MessageBus.cpp) | Publish–subscribe in about 20 lines. A listener that throws is logged and skipped: the others still run. |
| [`src/app/App.h`](src/app/App.h) | The composition root. Member order is lifetime order: the bus is built first and destroyed last. |
| [`src/monitoring/MeterReader.h`](src/monitoring/MeterReader.h) | An RAII thread: `std::thread` is the last member, so it starts only after everything it uses exists. The destructor stops and joins it. |
| [`src/database/Database.cpp`](src/database/Database.cpp) | RAII for the connection and for every statement. Values are bound, never pasted into SQL. |

## Requirements

Each requirement points to the code that meets it and the tests that prove it.

| ID | Requirement | How | Proven by |
| --- | --- | --- | --- |
| **R1** | Read the solar, house and battery meters every second | `MonitoringModule` publishes each reading on the bus | `publishesEveryMeter` |
| **R2** | Charge the battery with the solar surplus, and cover the house deficit from the battery. At most ±3 kW. No charging when full (100 %), no discharging when empty (≤ 5 %) | `EnergyController::decideSetpointW`, a pure function | `surplusChargesTheBattery`, `chargingIsLimitedByTheInverter`, `deficitDischargesTheBattery`, `fullBatteryDoesNotCharge`, `emptyBatteryDoesNotDischarge` |
| **R3** | Never act on a guess: if any value is missing, the setpoint is 0 W | `std::optional` for every value. A meter error clears the old value | `missingDataGivesSafeSetpoint`, `decidesOnceAllDataArrived`, `meterErrorForgetsTheOldValue` |
| **R4** | A broken meter never stops the other meters | The broken one publishes `error/measurement/<name>`, the loop goes on | `brokenMeterDoesNotStopTheOthers` |
| **R5** | Store every reading, decision and error, and answer "what is the latest value?" | `DatabaseModule` subscribes to everything. `Database` wraps SQLite | `storesEveryMessage`, `latestGivesTheNewestValue` |
| **R6** | *Quality: modularity + fault tolerance.* Modules never call each other, and one failing listener never stops the others | `MessageBus` + every topic name in `Topics.h` | `subscriberGetsMatchingTopic`, `otherTopicsAreIgnored`, `everySubscriberIsTold`, `brokenListenerDoesNotStopTheOthers` |
| **R7** | *Quality: responsiveness.* Slow meters never delay the 1-second decision | `--live`: a reader thread fills a `ReadingQueue`, the main loop takes from it | `noReadingIsLostBetweenThreads`, `readerPutsReadingsInTheQueue`, ThreadSanitizer |
| **R8** | *Quality: testability.* Every module is tested without hardware | `IMeter` + `FakeMeter`, constructor injection, `Database(":memory:")` | all 18 tests |

### Assumptions

- `+` means charge and `−` means discharge, in watts.
- One Linux board, no network. A cloud link is out of scope.
- Meters can be slow and can fail. A failure is reported, never replaced by a made-up value.
- Battery state of charge is in %: full = 100 %, empty = 5 % or less.

## Design

**Style.** Four architecture ideas, each doing one job:

- **Layered.** App → modules → bus → interfaces → platform. Dependencies only point down.
- **Event-driven (publish–subscribe).** Modules publish and subscribe by topic, like MQTT inside one program. A new consumer, such as a cloud uploader, is one new subscriber and no change anywhere else.
- **Modular monolith.** One CMake library per module, each with its own test program, linked into one binary. The bus is the seam for splitting into separate services later.
- **Hardware abstraction layer.** `IMeter` hides the hardware: fakes today, real meters (Modbus, serial) later, with no change above it.

### Classes

![Class diagram](docs/class-diagram.svg)

Source: [`docs/class-diagram.puml`](docs/class-diagram.puml)

### One second at runtime

![Sequence diagram: read, decide, store](docs/sequence-diagram.svg)

Source: [`docs/sequence-diagram.puml`](docs/sequence-diagram.puml)

### Patterns

| Pattern | Where | Why |
| --- | --- | --- |
| Dependency injection | constructors of every module | swap real parts for fakes in tests |
| Composition root | `App` | all wiring in one place, `main()` stays tiny |
| Observer (publish–subscribe) | `MessageBus` | modules only know the bus, never each other |
| Hardware abstraction layer | `IMeter` | business logic never sees hardware details |
| Producer–consumer | `MeterReader` → `ReadingQueue` → main loop | slow hardware never blocks the decision |
| Thread confinement | the bus and every module live on the main thread | zero locks in the business logic |
| RAII | `Database`, `Statement`, `MeterReader` | no leaked connection, statement or thread, even on exceptions |
| Pure function | `EnergyController::decideSetpointW` | the core rule is trivial to test |

## Key decisions

| Decision | Options considered | Choice | Why | Cost |
| --- | --- | --- | --- | --- |
| Hardware access | direct calls, an interface | `IMeter` + fakes | tests without hardware; real meters often arrive late | one small interface |
| Communication | direct calls, classic Observer, a bus | a topic bus | modules only know the bus, never each other | topics are strings; `Topics.h` keeps them in one place |
| Missing data | last known value, 0 W | 0 W | never act on a guess | some lost charging time during a meter fault |
| Threads | a mutex in every module, one queue at the border | one queue at the border | modules stay single-threaded, with zero locks | a reading waits up to 1 s; stopping takes up to 1 s |
| Storage | plain files, SQLite | SQLite | queryable, crash-safe, one file, no server | one dependency |
| Deployment | services + MQTT, one program | one program, internal bus | faster to build, test and debug | one crash stops every module; the bus is the seam to split later |

## Failure handling

| What fails | What happens | Proven by |
| --- | --- | --- |
| A meter cannot be read | `error/measurement/<name>` is published and stored; the other meters still publish; the old value is forgotten, so the setpoint is 0 W | `brokenMeterDoesNotStopTheOthers`, `meterErrorForgetsTheOldValue`, the demo at 20:00 |
| Data is missing at start | 0 W until all three values have arrived | `missingDataGivesSafeSetpoint`, `decidesOnceAllDataArrived` |
| A listener throws (for example, disk full) | the bus logs it to `stderr` and calls the next listener | `brokenListenerDoesNotStopTheOthers` |
| The database cannot be opened | an exception reaches `main()`, which prints `Fatal: …` and exits with code 1 | checked by hand |

## Threads

In `--live` mode there are two threads:

- The **reader thread** (`MeterReader`) is the only thread that touches the meters, so a slow meter only slows the reader.
- The **main thread** owns the bus and every module, so the business logic needs no locks.
- They share exactly two things: the `ReadingQueue` (a `std::mutex`; `takeAll()` swaps the whole buffer out, so the lock is held only for a moment) and a stop flag (`std::atomic<bool>`).
- Lifetime is RAII: the thread starts in the `MeterReader` constructor and is stopped and joined in its destructor.
- Proof: `noReadingIsLostBetweenThreads` pushes 1000 readings across threads (none lost, order kept), and a ThreadSanitizer build reports no data races.

## Build, run, test

```bash
sudo apt install cmake g++ libsqlite3-dev sqlite3   # once
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure      # 5 programs, 18 tests
```

Run a simulated day (single thread), or 5 seconds with 2 threads:

```bash
cd build
./home_solar_battery_manager
./home_solar_battery_manager --live
sqlite3 home-solar-battery-manager.db "SELECT * FROM readings;"
```

The simulated day, including a solar-meter failure at 20:00:

```text
06:00 dark morning: PV 0 W, house 400 W, battery 50%
    -> control/inverter_setpoint_w = -400 W
10:00 sunny: PV 4500 W, house 800 W, battery 60%
    -> control/inverter_setpoint_w = 3000 W
12:00 a little sun: PV 1500 W, house 1000 W, battery 70%
    -> control/inverter_setpoint_w = 500 W
15:00 battery full: PV 5000 W, house 700 W, battery 100%
    -> control/inverter_setpoint_w = 0 W
19:00 evening: PV 300 W, house 2200 W, battery 80%
    -> control/inverter_setpoint_w = -1900 W
20:00 PV meter fails: PV 0 W, house 1800 W, battery 78%
    ERROR: error/measurement/pv
    -> control/inverter_setpoint_w = 0 W

Rows stored by the database module: 24
Last setpoint, asked from the database module: 0 W
```

Check the threads with ThreadSanitizer:

```bash
cmake -B build-tsan -DCMAKE_CXX_FLAGS="-fsanitize=thread -g -O1" -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=thread"
cmake --build build-tsan
ctest --test-dir build-tsan
./build-tsan/home_solar_battery_manager --live
```

The class and sequence diagrams are drawn from the `.puml` files: `plantuml -tsvg docs/*.puml`.

### Project layout

```text
src/
  app/          App: the composition root
  bus/          MessageBus, Topics.h
  monitoring/   IMeter, FakeMeter, MonitoringModule, MeterReader, ReadingQueue
  energy/       EnergyController
  database/     Database (RAII SQLite), DatabaseModule
  main.cpp      creates the App and runs it
tests/          one test program per module + check.h (a tiny CHECK macro)
docs/           architecture.svg, class and sequence diagrams (.puml + .svg)
```

## Known limitations and next steps

Known limitations, on purpose for now:

- **Stale data:** a meter that goes silent (no value and no error) leaves its last value in `EnergyController`. Fix: timestamp each value and drop values older than a few seconds, with an injected clock so it stays testable.
- **Slow stop:** stopping `--live` takes up to 1 s, because the reader sleeps. Fix: wait on a `std::condition_variable` instead of sleeping (or `std::jthread` + `std::stop_token` after moving to C++20).
- **One process:** one crash stops every module. This was a deliberate trade-off (see [Key decisions](#key-decisions)).
- **No input checks:** a NaN or a 120 % battery value is not rejected yet.

Next steps:

- Real meters (for example `ModbusMeter : IMeter`), picked by a factory from a config file, so one build runs on every board.
- A real 1-second timer and a clean stop on `SIGTERM` for systemd.
- `unsubscribe` on the bus, so a module may be destroyed before the bus.
- Split into services over MQTT when isolation matters: put the bus behind an interface and swap in an MQTT client.

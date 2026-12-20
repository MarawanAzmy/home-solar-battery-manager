#include "DatabaseModule.h"
#include "Database.h"
#include "MessageBus.h"
#include "check.h"

static void storesEveryMessage() {
    MessageBus bus;
    Database db(":memory:");                          // in RAM: nothing left on disk
    DatabaseModule databaseModule(bus, db);

    bus.publish("measurement/pv", 1000);
    bus.publish("control/inverter_setpoint_w", 300);
    bus.publish("error/measurement/house", 1);

    CHECK(db.count() == 3);
}

static void latestGivesTheNewestValue() {
    MessageBus bus;
    Database db(":memory:");
    DatabaseModule databaseModule(bus, db);

    bus.publish("measurement/pv", 1000);
    bus.publish("measurement/pv", 1100);

    CHECK(near(databaseModule.latest("measurement/pv").value_or(-1), 1100));   // the newest, not the first
    CHECK(!databaseModule.latest("measurement/unknown").has_value());          // never stored: empty
}

int main() {
    storesEveryMessage();
    latestGivesTheNewestValue();
    return report();
}

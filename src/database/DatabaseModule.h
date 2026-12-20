#pragma once

#include <optional>
#include <string>

#include "Database.h"
#include "MessageBus.h"

// Stores every message in the database, and answers queries about the stored data.
class DatabaseModule {
public:
    DatabaseModule(MessageBus& bus, Database& db);   // subscribes to everything worth keeping

    std::optional<double> latest(const std::string& topic) const;   // the newest stored value

private:
    Database& db_;   // used, not owned: App owns the database
};

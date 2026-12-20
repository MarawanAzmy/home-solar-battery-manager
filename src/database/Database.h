#pragma once

#include <optional>
#include <string>

struct sqlite3;   // from <sqlite3.h>; only the .cpp needs the full header

// A tiny RAII wrapper around SQLite: the constructor opens the database and the
// destructor closes it, so the connection can never be left open by mistake.
class Database {
public:
    explicit Database(const std::string& path);   // ":memory:" = in RAM, great for tests
    ~Database();

    Database(const Database&) = delete;              // exactly one owner of the connection
    Database& operator=(const Database&) = delete;

    void insertReading(const std::string& topic, double value);
    std::optional<double> latest(const std::string& topic) const;   // empty = nothing stored yet
    int count() const;

private:
    void exec(const std::string& sql);

    sqlite3* db_ = nullptr;
};

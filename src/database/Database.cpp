#include "Database.h"

#include <sqlite3.h>

#include <stdexcept>

namespace {

// RAII again, for one SQL statement: it is always finalized, even on an early
// return or an exception.
class Statement {
public:
    Statement(sqlite3* db, const char* sql) {
        if (sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) != SQLITE_OK) {
            throw std::runtime_error(sqlite3_errmsg(db));
        }
    }
    ~Statement() { sqlite3_finalize(stmt_); }

    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    sqlite3_stmt* get() const { return stmt_; }

private:
    sqlite3_stmt* stmt_ = nullptr;
};

}  // namespace

Database::Database(const std::string& path) {
    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
        const std::string error = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw std::runtime_error("Cannot open database: " + error);
    }
    exec("CREATE TABLE IF NOT EXISTS readings ("
         " id    INTEGER PRIMARY KEY,"
         " time  TEXT DEFAULT CURRENT_TIMESTAMP,"
         " topic TEXT NOT NULL,"
         " value REAL NOT NULL)");
}

Database::~Database() {
    sqlite3_close(db_);
}

void Database::exec(const std::string& sql) {
    char* error = nullptr;
    if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &error) != SQLITE_OK) {
        const std::string message = error ? error : "unknown error";
        sqlite3_free(error);
        throw std::runtime_error("SQL error: " + message);
    }
}

void Database::insertReading(const std::string& topic, double value) {
    Statement s(db_, "INSERT INTO readings (topic, value) VALUES (?, ?)");
    // Values are bound, never pasted into the SQL text: no SQL injection.
    sqlite3_bind_text(s.get(), 1, topic.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(s.get(), 2, value);
    if (sqlite3_step(s.get()) != SQLITE_DONE) {
        throw std::runtime_error(sqlite3_errmsg(db_));
    }
}

std::optional<double> Database::latest(const std::string& topic) const {
    Statement s(db_, "SELECT value FROM readings WHERE topic = ? ORDER BY id DESC LIMIT 1");
    sqlite3_bind_text(s.get(), 1, topic.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(s.get()) == SQLITE_ROW) {
        return sqlite3_column_double(s.get(), 0);
    }
    return std::nullopt;   // nothing stored for this topic yet
}

int Database::count() const {
    Statement s(db_, "SELECT COUNT(*) FROM readings");
    sqlite3_step(s.get());
    return sqlite3_column_int(s.get(), 0);
}

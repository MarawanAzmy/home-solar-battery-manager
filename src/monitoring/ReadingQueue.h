#pragma once

#include <mutex>
#include <optional>
#include <string>
#include <vector>

struct Reading {
    std::string meterName;
    std::optional<double> value;   // empty = the meter could not be read
};

// The only object the two threads share: the reader thread pushes, the main
// thread takes. Every access holds the mutex.
class ReadingQueue {
public:
    void push(Reading reading);
    std::vector<Reading> takeAll();   // everything waiting, oldest first (empty if nothing)

private:
    std::mutex mutex_;
    std::vector<Reading> items_;
};

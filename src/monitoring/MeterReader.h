#pragma once

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

#include "IMeter.h"
#include "ReadingQueue.h"

// The reader thread: reads the meters and puts each reading in the queue.
// RAII: the thread starts in the constructor and is stopped + joined in the destructor.
class MeterReader {
public:
    MeterReader(std::vector<IMeter*> meters, ReadingQueue& queue,
                std::chrono::milliseconds period = std::chrono::seconds(1));
    ~MeterReader();

    MeterReader(const MeterReader&) = delete;              // one owner of the thread
    MeterReader& operator=(const MeterReader&) = delete;

private:
    void run();   // the thread's job: loop until running_ becomes false

    std::vector<IMeter*> meters_;        // touched ONLY by the reader thread
    ReadingQueue& queue_;
    std::chrono::milliseconds period_;
    std::atomic<bool> running_{true};    // set by the owner, checked by the thread on every loop
    std::thread thread_;                 // LAST member: it starts only after everything above is ready
};

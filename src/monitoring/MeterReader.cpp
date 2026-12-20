#include "MeterReader.h"

#include <utility>

MeterReader::MeterReader(std::vector<IMeter*> meters, ReadingQueue& queue,
                         std::chrono::milliseconds period)
    : meters_(std::move(meters)),
      queue_(queue),
      period_(period),
      thread_(&MeterReader::run, this) {}   // the thread starts HERE

MeterReader::~MeterReader() {
    running_ = false;   // ask the thread to stop
    thread_.join();     // wait until the thread has really finished
}

void MeterReader::run() {
    while (running_) {
        for (IMeter* meter : meters_) {
            queue_.push({meter->name(), meter->read()});   // read (may be slow), then hand it over
        }
        std::this_thread::sleep_for(period_);
    }
}

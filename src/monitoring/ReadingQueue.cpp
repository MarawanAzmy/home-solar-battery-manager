#include "ReadingQueue.h"

#include <utility>

void ReadingQueue::push(Reading reading) {
    std::lock_guard<std::mutex> lock(mutex_);   // unlocked automatically at the end of the scope
    items_.push_back(std::move(reading));
}

std::vector<Reading> ReadingQueue::takeAll() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Reading> all;
    all.swap(items_);                           // take everything, leave the queue empty
    return all;
}

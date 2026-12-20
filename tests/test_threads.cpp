#include <chrono>
#include <thread>
#include <vector>

#include "FakeMeter.h"
#include "MeterReader.h"
#include "ReadingQueue.h"
#include "check.h"

static void noReadingIsLostBetweenThreads() {
    ReadingQueue queue;
    std::thread producer([&queue] {                       // a second thread pushes 1000 readings
        for (int i = 0; i < 1000; ++i) queue.push({"pv", double(i)});
    });

    std::vector<Reading> received;                        // main takes them WHILE the producer pushes
    while (received.size() < 1000) {
        for (Reading& r : queue.takeAll()) received.push_back(r);
    }
    producer.join();

    CHECK(received.size() == 1000);                       // none lost
    bool inOrder = true;
    for (int i = 0; i < 1000; ++i) {
        if (!received[i].value || *received[i].value != i) inOrder = false;
    }
    CHECK(inOrder);                                       // and still in order
}

static void readerPutsReadingsInTheQueue() {
    FakeMeter pv("pv");
    pv.value = 4500;                                      // set before the thread starts
    ReadingQueue queue;
    std::vector<Reading> got;
    {
        MeterReader reader({&pv}, queue, std::chrono::milliseconds(1));   // the thread starts here
        for (int i = 0; i < 2000 && got.empty(); ++i) {                    // wait at most ~2 s
            for (Reading& r : queue.takeAll()) got.push_back(r);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }                                                     // stopped + joined here (RAII)

    CHECK(!got.empty());
    CHECK(!got.empty() && got[0].meterName == "pv");
    CHECK(!got.empty() && got[0].value && near(*got[0].value, 4500));
}

int main() {
    noReadingIsLostBetweenThreads();
    readerPutsReadingsInTheQueue();
    return report();
}

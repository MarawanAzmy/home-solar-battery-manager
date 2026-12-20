#pragma once
#include <cmath>
#include <iostream>

// A tiny test helper: CHECK(condition) prints a line if it fails.
inline int failures = 0;

#define CHECK(condition)                                                      \
    do {                                                                      \
        if (!(condition)) {                                                   \
            std::cout << "FAIL " << __FILE__ << ':' << __LINE__ << ": " << #condition << '\n'; \
            ++failures;                                                       \
        }                                                                     \
    } while (0)

inline bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

inline int report() {
    if (failures == 0) std::cout << "All tests passed\n";
    return failures == 0 ? 0 : 1;
}

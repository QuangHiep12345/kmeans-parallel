#include "timer.hpp"

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    Timer timer;

    if (timer.elapsed() != 0.0) {
        std::cerr << "elapsed() before start() must return 0.0\n";
        return 1;
    }

    timer.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    const double first = timer.elapsed();

    // Bien rong de tranh flaky khi may dang tai nang.
    if (first < 0.05 || first > 2.0) {
        std::cerr << "Unexpected elapsed time after 100 ms sleep: " << first << " s\n";
        return 1;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    const double second = timer.elapsed();
    if (second < first) {
        std::cerr << "elapsed() must not stop the timer\n";
        return 1;
    }

    return 0;
}

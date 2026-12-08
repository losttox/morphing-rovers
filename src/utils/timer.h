#pragma once

#include <chrono>

using namespace std;

namespace morphing {

class Timer {
public:
    using Clock = chrono::steady_clock;

    Timer() : start_(Clock::now()) {}
    void reset() noexcept { start_ = Clock::now(); }
    double seconds() const noexcept {
        return chrono::duration<double>(Clock::now() - start_).count();
    }

private:
    Clock::time_point start_;
};

}

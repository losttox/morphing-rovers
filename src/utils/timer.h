#pragma once

#include <chrono>

namespace morphing {

class Timer {
public:
    using Clock = std::chrono::steady_clock;

    Timer() : start_(Clock::now()) {}
    void reset() noexcept { start_ = Clock::now(); }
    double seconds() const noexcept {
        return std::chrono::duration<double>(Clock::now() - start_).count();
    }

private:
    Clock::time_point start_;
};

}  // namespace morphing

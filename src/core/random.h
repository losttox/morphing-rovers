#pragma once

#include <cstdint>
#include <random>

namespace morphing {

class Random {
public:
    explicit Random(std::uint64_t seed) : engine_(seed) {}

    std::mt19937_64& engine() noexcept { return engine_; }
    double uniform(double low, double high);
    double normal(double mean = 0.0, double standardDeviation = 1.0);
    bool event(double probability);

private:
    std::mt19937_64 engine_;
};

}  // namespace morphing

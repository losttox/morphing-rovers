#pragma once

#include <cstdint>
#include <random>
#include <string>

namespace morphing {

using namespace std;

class Random {
public:
    explicit Random(uint64_t seed) : engine_(seed) {}

    mt19937_64& engine() noexcept { return engine_; }
    double uniform(double low, double high);
    double normal(double mean = 0.0, double standardDeviation = 1.0);
    bool event(double probability);
    string serializeState() const;
    void restoreState(const string& state);

private:
    mt19937_64 engine_;
};

}

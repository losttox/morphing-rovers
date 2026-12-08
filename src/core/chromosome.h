#pragma once

#include <cstddef>
#include <random>
#include <vector>

using namespace std;

namespace morphing {

constexpr size_t kMaskParameters = 484;
constexpr size_t kNetworkParameters = 18'642;
constexpr size_t kIntegerParameters = 7;
constexpr size_t kChromosomeSize = 19'133;

struct ProblemBounds {
    vector<double> lower;
    vector<double> upper;
    size_t integerCount = 0;

    void validate() const;
};

class Chromosome {
public:
    explicit Chromosome(vector<double> values);

    static Chromosome random(const ProblemBounds& bounds, mt19937_64& engine);

    const vector<double>& values() const noexcept { return values_; }
    vector<double>& values() noexcept { return values_; }
    size_t size() const noexcept { return values_.size(); }
    void validate(const ProblemBounds& bounds) const;

private:
    vector<double> values_;
};

}

#pragma once

#include <cstddef>
#include <random>
#include <vector>

namespace morphing {

constexpr std::size_t kMaskParameters = 484;
constexpr std::size_t kNetworkParameters = 18'642;
constexpr std::size_t kIntegerParameters = 7;
constexpr std::size_t kChromosomeSize = 19'133;

struct ProblemBounds {
    std::vector<double> lower;
    std::vector<double> upper;
    std::size_t integerCount = 0;

    void validate() const;
};

class Chromosome {
public:
    explicit Chromosome(std::vector<double> values);

    static Chromosome random(const ProblemBounds& bounds, std::mt19937_64& engine);

    const std::vector<double>& values() const noexcept { return values_; }
    std::vector<double>& values() noexcept { return values_; }
    std::size_t size() const noexcept { return values_.size(); }
    void validate(const ProblemBounds& bounds) const;

private:
    std::vector<double> values_;
};

}  // namespace morphing

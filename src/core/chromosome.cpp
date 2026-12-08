#include "core/chromosome.h"

#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

namespace morphing {

void ProblemBounds::validate() const {
    if (lower.size() != upper.size() || lower.size() != kChromosomeSize) {
        throw std::invalid_argument("Evaluator bounds must contain exactly 19,133 variables");
    }
    if (integerCount != kIntegerParameters || integerCount > lower.size()) {
        throw std::invalid_argument("Evaluator must report seven integer variables");
    }
    const std::size_t integerStart = lower.size() - integerCount;
    for (std::size_t i = 0; i < lower.size(); ++i) {
        if (!std::isfinite(lower[i]) || !std::isfinite(upper[i]) || lower[i] > upper[i]) {
            throw std::invalid_argument("Evaluator returned invalid variable bounds");
        }
        if (i >= integerStart &&
            (std::floor(lower[i]) != lower[i] || std::floor(upper[i]) != upper[i])) {
            throw std::invalid_argument("Evaluator returned non-integral bounds for an integer variable");
        }
    }
}

Chromosome::Chromosome(std::vector<double> values) : values_(std::move(values)) {
    if (values_.size() != kChromosomeSize) {
        throw std::invalid_argument("Chromosome must contain exactly 19,133 values");
    }
}

Chromosome Chromosome::random(const ProblemBounds& bounds, std::mt19937_64& engine) {
    bounds.validate();
    std::vector<double> values(bounds.lower.size());
    const std::size_t integerStart = values.size() - bounds.integerCount;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i >= integerStart) {
            const auto low = static_cast<long long>(bounds.lower[i]);
            const auto high = static_cast<long long>(bounds.upper[i]);
            std::uniform_int_distribution<long long> distribution(low, high);
            values[i] = static_cast<double>(distribution(engine));
        } else {
            std::uniform_real_distribution<double> distribution(bounds.lower[i], bounds.upper[i]);
            values[i] = distribution(engine);
        }
    }
    return Chromosome(std::move(values));
}

void Chromosome::validate(const ProblemBounds& bounds) const {
    bounds.validate();
    if (values_.size() != bounds.lower.size()) {
        throw std::invalid_argument("Chromosome size does not match evaluator bounds");
    }
    const std::size_t integerStart = values_.size() - bounds.integerCount;
    for (std::size_t i = 0; i < values_.size(); ++i) {
        const double value = values_[i];
        if (!std::isfinite(value)) {
            throw std::invalid_argument("Chromosome values must all be finite");
        }
        if (value < bounds.lower[i] || value > bounds.upper[i]) {
            throw std::out_of_range("Chromosome value is outside evaluator bounds at index " +
                                    std::to_string(i));
        }
        if (i >= integerStart && std::floor(value) != value) {
            throw std::invalid_argument("The final seven chromosome values must be integers");
        }
    }
}

}  // namespace morphing

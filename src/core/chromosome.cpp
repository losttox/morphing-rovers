#include "core/chromosome.h"

#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

using namespace std;

namespace morphing {

void ProblemBounds::validate() const {
    if (lower.size() != upper.size() || lower.size() != kChromosomeSize) {
        throw invalid_argument("Evaluator bounds must contain exactly 19,133 variables");
    }
    if (integerCount != kIntegerParameters || integerCount > lower.size()) {
        throw invalid_argument("Evaluator must report seven integer variables");
    }
    const size_t integerStart = lower.size() - integerCount;
    for (size_t i = 0; i < lower.size(); ++i) {
        if (!isfinite(lower[i]) || !isfinite(upper[i]) || lower[i] > upper[i]) {
            throw invalid_argument("Evaluator returned invalid variable bounds");
        }
        if (i >= integerStart &&
            (floor(lower[i]) != lower[i] || floor(upper[i]) != upper[i])) {
            throw invalid_argument("Evaluator returned non-integral bounds for an integer variable");
        }
    }
}

Chromosome::Chromosome(vector<double> values) : values_(move(values)) {
    if (values_.size() != kChromosomeSize) {
        throw invalid_argument("Chromosome must contain exactly 19,133 values");
    }
}

Chromosome Chromosome::random(const ProblemBounds& bounds, mt19937_64& engine) {
    bounds.validate();
    vector<double> values(bounds.lower.size());
    const size_t integerStart = values.size() - bounds.integerCount;
    for (size_t i = 0; i < values.size(); ++i) {
        if (i >= integerStart) {
            const auto low = static_cast<long long>(bounds.lower[i]);
            const auto high = static_cast<long long>(bounds.upper[i]);
            uniform_int_distribution<long long> distribution(low, high);
            values[i] = static_cast<double>(distribution(engine));
        } else {
            uniform_real_distribution<double> distribution(bounds.lower[i], bounds.upper[i]);
            values[i] = distribution(engine);
        }
    }
    return Chromosome(move(values));
}

void Chromosome::validate(const ProblemBounds& bounds) const {
    bounds.validate();
    if (values_.size() != bounds.lower.size()) {
        throw invalid_argument("Chromosome size does not match evaluator bounds");
    }
    const size_t integerStart = values_.size() - bounds.integerCount;
    for (size_t i = 0; i < values_.size(); ++i) {
        const double value = values_[i];
        if (!isfinite(value)) {
            throw invalid_argument("Chromosome values must all be finite");
        }
        if (value < bounds.lower[i] || value > bounds.upper[i]) {
            throw out_of_range("Chromosome value is outside evaluator bounds at index " +
                                    to_string(i));
        }
        if (i >= integerStart && floor(value) != value) {
            throw invalid_argument("The final seven chromosome values must be integers");
        }
    }
}

}

#include "core/random.h"

#include <stdexcept>
#include <sstream>

namespace morphing {

double Random::uniform(double low, double high) {
    if (low > high) throw std::invalid_argument("uniform() requires low <= high");
    return std::uniform_real_distribution<double>(low, high)(engine_);
}

double Random::normal(double mean, double standardDeviation) {
    if (standardDeviation < 0.0) {
        throw std::invalid_argument("normal() requires a non-negative standard deviation");
    }
    return std::normal_distribution<double>(mean, standardDeviation)(engine_);
}

bool Random::event(double probability) {
    if (probability < 0.0 || probability > 1.0) {
        throw std::invalid_argument("event() probability must be in [0, 1]");
    }
    return std::bernoulli_distribution(probability)(engine_);
}

std::string Random::serializeState() const {
    std::ostringstream output;
    output << engine_;
    return output.str();
}

void Random::restoreState(const std::string& state) {
    std::istringstream input(state);
    input >> engine_;
    if (!input) throw std::invalid_argument("Invalid random generator checkpoint state");
}

}  // namespace morphing

#include "core/random.h"

#include <stdexcept>
#include <sstream>

namespace morphing {

using namespace std;

double Random::uniform(double low, double high) {
    if (low > high) throw invalid_argument("uniform() requires low <= high");
    return uniform_real_distribution<double>(low, high)(engine_);
}

double Random::normal(double mean, double standardDeviation) {
    if (standardDeviation < 0.0) {
        throw invalid_argument("normal() requires a non-negative standard deviation");
    }
    return normal_distribution<double>(mean, standardDeviation)(engine_);
}

bool Random::event(double probability) {
    if (probability < 0.0 || probability > 1.0) {
        throw invalid_argument("event() probability must be in [0, 1]");
    }
    return bernoulli_distribution(probability)(engine_);
}

string Random::serializeState() const {
    ostringstream output;
    output << engine_;
    return output.str();
}

void Random::restoreState(const string& state) {
    istringstream input(state);
    input >> engine_;
    if (!input) throw invalid_argument("Invalid random generator checkpoint state");
}

}

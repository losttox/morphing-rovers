#include "core/chromosome.h"

#include <cassert>
#include <stdexcept>
#include <vector>

int main() {
    using namespace morphing;

    ProblemBounds bounds;
    bounds.lower.assign(kChromosomeSize, -100.0);
    bounds.upper.assign(kChromosomeSize, 100.0);
    bounds.integerCount = kIntegerParameters;
    const std::size_t integerStart = kChromosomeSize - kIntegerParameters;
    for (std::size_t i = integerStart; i < kChromosomeSize; ++i) {
        bounds.lower[i] = 0.0;
        bounds.upper[i] = 6.0;
    }

    Chromosome candidate(std::vector<double>(kChromosomeSize, 0.0));
    candidate.validate(bounds);
    assert(candidate.size() == 19'133);

    bool rejectedWrongLength = false;
    try {
        Chromosome invalid(std::vector<double>(kChromosomeSize - 1, 0.0));
    } catch (const std::invalid_argument&) {
        rejectedWrongLength = true;
    }
    assert(rejectedWrongLength);

    candidate.values()[integerStart] = 0.5;
    bool rejectedFractionalInteger = false;
    try {
        candidate.validate(bounds);
    } catch (const std::invalid_argument&) {
        rejectedFractionalInteger = true;
    }
    assert(rejectedFractionalInteger);
    return 0;
}

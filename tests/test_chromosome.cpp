#include "core/chromosome.h"
#include "core/random.h"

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

    Random first(2026);
    Random second(2026);
    const auto sampleA = Chromosome::random(bounds, first.engine());
    const auto sampleB = Chromosome::random(bounds, second.engine());
    assert(sampleA.values() == sampleB.values());
    sampleA.validate(bounds);

    Random continuing(17);
    static_cast<void>(continuing.uniform(-1.0, 1.0));
    const auto randomState = continuing.serializeState();
    const double expectedNext = continuing.uniform(-1.0, 1.0);
    Random restored(0);
    restored.restoreState(randomState);
    assert(restored.uniform(-1.0, 1.0) == expectedNext);
    return 0;
}

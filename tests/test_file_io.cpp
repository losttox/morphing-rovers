#include "utils/file_io.h"

#include <cassert>
#include <filesystem>
#include <string>

using namespace std;

int main() {
    using namespace morphing;

    const auto testRoot = filesystem::current_path() / "build" / "state-test-root";
    filesystem::remove_all(testRoot);

    OptimizerState expected;
    expected.algorithm = "evolution_strategy";
    expected.checkpointName = "es-seed-17-best";
    expected.randomState = "17 42 99";
    expected.seed = 17;
    expected.evaluations = 26;
    expected.bestFitness = 7.5;
    expected.elapsedSeconds = 123.25;
    expected.maskSigma = 0.15;
    expected.networkSigma = 0.055;
    expected.maskAttempts = 4;
    expected.maskSuccesses = 1;
    expected.networkAttempts = 3;
    expected.networkSuccesses = 2;
    expected.nextBlockMask = false;

    saveOptimizerState(testRoot, "resume-test", expected);
    const auto restored = loadOptimizerState(testRoot, "resume-test");
    assert(restored.algorithm == expected.algorithm);
    assert(restored.checkpointName == expected.checkpointName);
    assert(restored.randomState == expected.randomState);
    assert(restored.seed == expected.seed);
    assert(restored.evaluations == expected.evaluations);
    assert(restored.bestFitness == expected.bestFitness);
    assert(restored.elapsedSeconds == expected.elapsedSeconds);
    assert(restored.maskSigma == expected.maskSigma);
    assert(restored.networkSigma == expected.networkSigma);
    assert(restored.maskAttempts == expected.maskAttempts);
    assert(restored.maskSuccesses == expected.maskSuccesses);
    assert(restored.networkAttempts == expected.networkAttempts);
    assert(restored.networkSuccesses == expected.networkSuccesses);
    assert(restored.nextBlockMask == expected.nextBlockMask);

    filesystem::remove_all(testRoot);
    return 0;
}

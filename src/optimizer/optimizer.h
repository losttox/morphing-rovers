#pragma once

#include "core/chromosome.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace morphing {

class EvaluatorClient;

struct SearchOptions {
    std::uint64_t seed = 1;
    std::size_t evaluationBudget = 10;
    std::size_t checkpointInterval = 1;
    std::string resumeState;
};

struct HistoryPoint {
    std::size_t evaluation = 0;
    double bestFitness = 0.0;
    double elapsedSeconds = 0.0;
};

struct SearchResult {
    Chromosome best;
    double bestFitness;
    std::size_t evaluations = 0;
    double elapsedSeconds = 0.0;
    std::vector<HistoryPoint> history;
};

struct OptimizerState {
    std::string algorithm;
    std::string checkpointName;
    std::string randomState;
    std::uint64_t seed = 0;
    std::size_t evaluations = 0;
    double bestFitness = 0.0;
    double elapsedSeconds = 0.0;
    double maskSigma = 0.0;
    double networkSigma = 0.0;
    std::size_t maskAttempts = 0;
    std::size_t maskSuccesses = 0;
    std::size_t networkAttempts = 0;
    std::size_t networkSuccesses = 0;
    bool nextBlockMask = true;
};

}  // namespace morphing

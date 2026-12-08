#pragma once

#include "core/chromosome.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace morphing {

class EvaluatorClient;

struct SearchOptions {
    std::uint64_t seed = 1;
    std::size_t evaluationBudget = 10;
    std::size_t checkpointInterval = 1;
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

}  // namespace morphing

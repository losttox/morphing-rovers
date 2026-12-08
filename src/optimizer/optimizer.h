#pragma once

#include "core/chromosome.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace morphing {

using namespace std;

class EvaluatorClient;

struct SearchOptions {
    uint64_t seed = 1;
    size_t evaluationBudget = 10;
    size_t checkpointInterval = 1;
    string resumeState;
};

struct HistoryPoint {
    size_t evaluation = 0;
    double bestFitness = 0.0;
    double elapsedSeconds = 0.0;
};

struct SearchResult {
    Chromosome best;
    double bestFitness;
    size_t evaluations = 0;
    double elapsedSeconds = 0.0;
    vector<HistoryPoint> history;
};

struct OptimizerState {
    string algorithm;
    string checkpointName;
    string randomState;
    uint64_t seed = 0;
    size_t evaluations = 0;
    double bestFitness = 0.0;
    double elapsedSeconds = 0.0;
    double maskSigma = 0.0;
    double networkSigma = 0.0;
    size_t maskAttempts = 0;
    size_t maskSuccesses = 0;
    size_t networkAttempts = 0;
    size_t networkSuccesses = 0;
    bool nextBlockMask = true;
};

}

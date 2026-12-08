#pragma once

#include "optimizer/optimizer.h"

#include <cstdint>
#include <filesystem>
#include <string>

namespace morphing {

using namespace std;

void appendFitnessHistory(const filesystem::path& projectRoot,
                          const string& algorithm, uint64_t seed,
                          const HistoryPoint& point);
void appendExperimentSummary(const filesystem::path& projectRoot,
                             const string& algorithm, uint64_t seed,
                             size_t evaluationBudget, double bestFitness,
                             double elapsedSeconds, const string& notes);
void saveOptimizerState(const filesystem::path& projectRoot, const string& name,
                        const OptimizerState& state);
OptimizerState loadOptimizerState(const filesystem::path& projectRoot,
                                  const string& name);

}

#pragma once

#include "optimizer/optimizer.h"

#include <cstdint>
#include <filesystem>
#include <string>

namespace morphing {

void appendFitnessHistory(const std::filesystem::path& projectRoot,
                          const std::string& algorithm, std::uint64_t seed,
                          const HistoryPoint& point);
void appendExperimentSummary(const std::filesystem::path& projectRoot,
                             const std::string& algorithm, std::uint64_t seed,
                             std::size_t evaluationBudget, double bestFitness,
                             double elapsedSeconds, const std::string& notes);

}  // namespace morphing

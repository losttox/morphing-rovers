#pragma once

#include "optimizer/optimizer.h"

namespace morphing {

struct EvaluatedChromosome;

struct EvolutionOptions {
    SearchOptions search;
    double maskSigmaFraction = 0.1;
    double networkSigmaFraction = 0.1;
    std::size_t adaptationWindow = 10;
};

class EvolutionStrategy {
public:
    SearchResult run(EvaluatorClient& evaluator, const EvaluatedChromosome& baseline,
                     const EvolutionOptions& options) const;
};

}  // namespace morphing

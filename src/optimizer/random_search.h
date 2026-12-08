#pragma once

#include "optimizer/optimizer.h"

namespace morphing {

struct EvaluatedChromosome;

class RandomSearch {
public:
    SearchResult run(EvaluatorClient& evaluator, const EvaluatedChromosome& baseline,
                     const SearchOptions& options) const;
};

}  // namespace morphing

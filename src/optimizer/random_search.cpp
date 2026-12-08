#include "optimizer/random_search.h"

#include "core/random.h"
#include "optimizer/selection.h"
#include "utils/evaluator_client.h"
#include "utils/file_io.h"
#include "utils/timer.h"

#include <stdexcept>
#include <string>
#include <utility>

namespace morphing {

SearchResult RandomSearch::run(EvaluatorClient& evaluator,
                               const EvaluatedChromosome& baseline,
                               const SearchOptions& options) const {
    if (options.evaluationBudget == 0) {
        throw std::invalid_argument("Random Search needs a positive evaluation budget");
    }
    if (options.checkpointInterval == 0) {
        throw std::invalid_argument("Checkpoint interval must be positive");
    }
    baseline.chromosome.validate(evaluator.bounds());

    SearchResult result{baseline.chromosome, baseline.fitness, 0, 0.0, {}};
    Random random(options.seed);
    Timer timer;
    const std::string checkpointName = "random-seed-" + std::to_string(options.seed) + "-best";
    evaluator.save(checkpointName, result.best, result.bestFitness);

    for (std::size_t evaluation = 1; evaluation <= options.evaluationBudget; ++evaluation) {
        // This deliberately samples the legal box uniformly as a simple, transparent baseline.
        // The seven categorical/integer genes are sampled as integers by Chromosome::random.
        Chromosome candidate = Chromosome::random(evaluator.bounds(), random.engine());
        const double fitness = evaluator.evaluate(candidate);
        if (isBetterFitness(fitness, result.bestFitness)) {
            result.best = std::move(candidate);
            result.bestFitness = fitness;
            evaluator.save(checkpointName, result.best, result.bestFitness);
        }

        result.evaluations = evaluation;
        result.elapsedSeconds = timer.seconds();
        result.history.push_back({evaluation, result.bestFitness, result.elapsedSeconds});
        appendFitnessHistory(evaluator.projectRoot(), "random_search", options.seed,
                             result.history.back());

        if (evaluation % options.checkpointInterval == 0) {
            evaluator.save(checkpointName, result.best, result.bestFitness);
        }
    }

    result.elapsedSeconds = timer.seconds();
    appendExperimentSummary(evaluator.projectRoot(), "random_search", options.seed,
                           options.evaluationBudget,
                           result.bestFitness, result.elapsedSeconds,
                           "Uniform sampling within evaluator bounds; baseline retained");
    return result;
}

}  // namespace morphing

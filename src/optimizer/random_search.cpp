#include "optimizer/random_search.h"

#include "core/random.h"
#include "optimizer/selection.h"
#include "utils/evaluator_client.h"
#include "utils/file_io.h"
#include "utils/timer.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <cmath>

using namespace std;

namespace morphing {

SearchResult RandomSearch::run(EvaluatorClient& evaluator,
                               const EvaluatedChromosome& baseline,
                               const SearchOptions& options) const {
    if (options.evaluationBudget == 0) {
        throw invalid_argument("Random Search needs a positive evaluation budget");
    }
    if (options.checkpointInterval == 0) {
        throw invalid_argument("Checkpoint interval must be positive");
    }
    baseline.chromosome.validate(evaluator.bounds());

    Random random(options.seed);
    Timer timer;
    const string checkpointName = "random-seed-" + to_string(options.seed) + "-best";
    const string stateName = "random-seed-" + to_string(options.seed) + "-state";
    SearchResult result{baseline.chromosome, baseline.fitness, 0, 0.0, {}};
    size_t firstEvaluation = 1;
    size_t evaluationsAtStart = 0;
    double elapsedBeforeResume = 0.0;

    if (!options.resumeState.empty()) {
        const auto state = loadOptimizerState(evaluator.projectRoot(), options.resumeState);
        if (state.algorithm != "random_search" || state.seed != options.seed ||
            state.checkpointName != checkpointName) {
            throw invalid_argument("Resume state does not match Random Search seed or checkpoint");
        }
        const auto saved = evaluator.load(checkpointName);
        if (abs(saved.fitness - state.bestFitness) > 1e-10) {
            throw runtime_error("Random Search checkpoint and state scores do not match");
        }
        result.best = saved.chromosome;
        result.bestFitness = saved.fitness;
        result.evaluations = state.evaluations;
        evaluationsAtStart = state.evaluations;
        firstEvaluation = state.evaluations + 1;
        elapsedBeforeResume = state.elapsedSeconds;
        random.restoreState(state.randomState);
    } else {
        evaluator.save(checkpointName, result.best, result.bestFitness);
        OptimizerState initialState;
        initialState.algorithm = "random_search";
        initialState.checkpointName = checkpointName;
        initialState.seed = options.seed;
        initialState.bestFitness = result.bestFitness;
        initialState.randomState = random.serializeState();
        saveOptimizerState(evaluator.projectRoot(), stateName, initialState);
    }

    for (size_t evaluation = firstEvaluation; evaluation <= options.evaluationBudget; ++evaluation) {


        Chromosome candidate = Chromosome::random(evaluator.bounds(), random.engine());
        const double fitness = evaluator.evaluate(candidate);
        if (isBetterFitness(fitness, result.bestFitness)) {
            result.best = move(candidate);
            result.bestFitness = fitness;
        }

        result.evaluations = evaluation;
        result.elapsedSeconds = elapsedBeforeResume + timer.seconds();
        result.history.push_back({evaluation, result.bestFitness, result.elapsedSeconds});
        appendFitnessHistory(evaluator.projectRoot(), "random_search", options.seed,
                             result.history.back());

        if (evaluation % options.checkpointInterval == 0) {
            evaluator.save(checkpointName, result.best, result.bestFitness);
            OptimizerState state;
            state.algorithm = "random_search";
            state.checkpointName = checkpointName;
            state.seed = options.seed;
            state.evaluations = evaluation;
            state.bestFitness = result.bestFitness;
            state.elapsedSeconds = result.elapsedSeconds;
            state.randomState = random.serializeState();
            saveOptimizerState(evaluator.projectRoot(), stateName, state);
        }
    }

    result.elapsedSeconds = elapsedBeforeResume + timer.seconds();
    evaluator.save(checkpointName, result.best, result.bestFitness);
    OptimizerState finalState;
    finalState.algorithm = "random_search";
    finalState.checkpointName = checkpointName;
    finalState.seed = options.seed;
    finalState.evaluations = result.evaluations;
    finalState.bestFitness = result.bestFitness;
    finalState.elapsedSeconds = result.elapsedSeconds;
    finalState.randomState = random.serializeState();
    saveOptimizerState(evaluator.projectRoot(), stateName, finalState);
    if (result.evaluations > evaluationsAtStart) {
        appendExperimentSummary(evaluator.projectRoot(), "random_search", options.seed,
                               options.evaluationBudget,
                               result.bestFitness, result.elapsedSeconds,
                               "Uniform sampling within evaluator bounds; baseline retained");
    }
    return result;
}

}

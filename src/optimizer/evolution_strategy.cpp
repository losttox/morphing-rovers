#include "optimizer/evolution_strategy.h"

#include "core/random.h"
#include "optimizer/selection.h"
#include "utils/evaluator_client.h"
#include "utils/file_io.h"
#include "utils/timer.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

namespace morphing {
namespace {

double rootMeanSquare(const vector<double>& values, size_t begin, size_t end) {
    double sumSquares = 0.0;
    for (size_t i = begin; i < end; ++i) sumSquares += values[i] * values[i];
    return sqrt(sumSquares / static_cast<double>(end - begin));
}

Chromosome perturb(const Chromosome& parent, const ProblemBounds& bounds,
                   size_t begin, size_t end,
                   const vector<double>& steps, double direction) {
    auto values = parent.values();
    for (size_t i = begin; i < end; ++i) {
        const double proposal = values[i] + direction * steps[i - begin];
        values[i] = clamp(proposal, bounds.lower[i], bounds.upper[i]);
    }
    return Chromosome(move(values));
}

void updateSigma(double& sigma, double referenceScale, size_t attempts,
                 size_t successes, size_t adaptationWindow) {
    if (attempts < adaptationWindow) return;

    const double successRate = static_cast<double>(successes) / static_cast<double>(attempts);
    sigma *= successRate > 0.2 ? 1.2 : 0.82;
    sigma = clamp(sigma, referenceScale * 0.001, referenceScale * 0.5);
}

}

SearchResult EvolutionStrategy::run(EvaluatorClient& evaluator,
                                    const EvaluatedChromosome& baseline,
                                    const EvolutionOptions& options) const {
    const auto& search = options.search;
    if (search.evaluationBudget == 0) {
        throw invalid_argument("Evolution Strategy needs a positive evaluation budget");
    }
    if (search.checkpointInterval == 0 || options.adaptationWindow == 0) {
        throw invalid_argument("Checkpoint interval and adaptation window must be positive");
    }
    if (!isfinite(options.maskSigmaFraction) || options.maskSigmaFraction <= 0.0 ||
        !isfinite(options.networkSigmaFraction) || options.networkSigmaFraction <= 0.0 ||
        options.maskSigmaFraction > 0.5 || options.networkSigmaFraction > 0.5) {
        throw invalid_argument("Initial mutation fractions must be in (0, 0.5]");
    }
    baseline.chromosome.validate(evaluator.bounds());

    const size_t maskBegin = 0;
    const size_t maskEnd = kMaskParameters;
    const size_t networkBegin = maskEnd;
    const size_t networkEnd = kChromosomeSize - kIntegerParameters;
    const auto& exampleValues = baseline.chromosome.values();
    const double maskScale = max(rootMeanSquare(exampleValues, maskBegin, maskEnd), 1e-12);
    const double networkScale = max(rootMeanSquare(exampleValues, networkBegin, networkEnd), 1e-12);

    Random random(search.seed);
    Timer timer;
    const string checkpointName = "es-seed-" + to_string(search.seed) + "-best";
    const string stateName = "es-seed-" + to_string(search.seed) + "-state";
    SearchResult result{baseline.chromosome, baseline.fitness, 0, 0.0, {}};
    size_t evaluationsAtStart = 0;
    OptimizerState state;
    state.algorithm = "evolution_strategy";
    state.checkpointName = checkpointName;
    state.seed = search.seed;
    state.bestFitness = baseline.fitness;
    state.maskSigma = options.maskSigmaFraction * maskScale;
    state.networkSigma = options.networkSigmaFraction * networkScale;
    state.randomState = random.serializeState();

    if (!search.resumeState.empty()) {
        state = loadOptimizerState(evaluator.projectRoot(), search.resumeState);
        if (state.algorithm != "evolution_strategy" || state.seed != search.seed ||
            state.checkpointName != checkpointName) {
            throw invalid_argument("Resume state does not match Evolution Strategy seed or checkpoint");
        }
        const auto saved = evaluator.load(checkpointName);
        if (abs(saved.fitness - state.bestFitness) > 1e-10) {
            throw runtime_error("Evolution Strategy checkpoint and state scores do not match");
        }
        result.best = saved.chromosome;
        result.bestFitness = saved.fitness;
        result.evaluations = state.evaluations;
        evaluationsAtStart = state.evaluations;
        result.elapsedSeconds = state.elapsedSeconds;
        random.restoreState(state.randomState);
    } else {
        evaluator.save(checkpointName, result.best, result.bestFitness);
        saveOptimizerState(evaluator.projectRoot(), stateName, state);
    }

    const double elapsedBeforeResume = state.elapsedSeconds;
    bool checkpointDue = false;
    while (result.evaluations < search.evaluationBudget) {
        const bool mutateMask = state.nextBlockMask;
        const size_t begin = mutateMask ? maskBegin : networkBegin;
        const size_t end = mutateMask ? maskEnd : networkEnd;
        const double sigma = mutateMask ? state.maskSigma : state.networkSigma;
        vector<double> steps(end - begin);
        for (double& step : steps) step = random.normal(0.0, sigma);

        const Chromosome parent = result.best;
        const double parentFitness = result.bestFitness;
        vector<HistoryPoint> pendingHistory;
        const auto scoreCandidate = [&](const Chromosome& candidate) {
            const double fitness = evaluator.evaluate(candidate);
            ++result.evaluations;
            if (isBetterFitness(fitness, result.bestFitness)) {
                result.best = candidate;
                result.bestFitness = fitness;
            }
            result.elapsedSeconds = elapsedBeforeResume + timer.seconds();
            result.history.push_back({result.evaluations, result.bestFitness, result.elapsedSeconds});
            pendingHistory.push_back(result.history.back());
            return fitness;
        };

        const Chromosome positive = perturb(parent, evaluator.bounds(), begin, end, steps, 1.0);
        scoreCandidate(positive);
        checkpointDue = checkpointDue ||
                        (result.evaluations % search.checkpointInterval == 0);


        if (result.evaluations < search.evaluationBudget) {
            const Chromosome negative = perturb(parent, evaluator.bounds(), begin, end, steps, -1.0);
            scoreCandidate(negative);
            checkpointDue = checkpointDue ||
                            (result.evaluations % search.checkpointInterval == 0);
        }

        const bool success = isBetterFitness(result.bestFitness, parentFitness);
        if (mutateMask) {
            ++state.maskAttempts;
            if (success) ++state.maskSuccesses;
            if (state.maskAttempts >= options.adaptationWindow) {
                updateSigma(state.maskSigma, maskScale, state.maskAttempts,
                            state.maskSuccesses, options.adaptationWindow);
                state.maskAttempts = state.maskSuccesses = 0;
            }
        } else {
            ++state.networkAttempts;
            if (success) ++state.networkSuccesses;
            if (state.networkAttempts >= options.adaptationWindow) {
                updateSigma(state.networkSigma, networkScale, state.networkAttempts,
                            state.networkSuccesses, options.adaptationWindow);
                state.networkAttempts = state.networkSuccesses = 0;
            }
        }
        state.nextBlockMask = !mutateMask;

        for (const auto& point : pendingHistory) {
            appendFitnessHistory(evaluator.projectRoot(), "evolution_strategy", search.seed, point);
        }

        const bool atBudget = result.evaluations >= search.evaluationBudget;
        if (checkpointDue || atBudget) {
            evaluator.save(checkpointName, result.best, result.bestFitness);
            state.evaluations = result.evaluations;
            state.bestFitness = result.bestFitness;
            state.elapsedSeconds = elapsedBeforeResume + timer.seconds();
            state.randomState = random.serializeState();
            saveOptimizerState(evaluator.projectRoot(), stateName, state);
            checkpointDue = false;
        }
    }

    result.elapsedSeconds = state.elapsedSeconds;
    if (result.evaluations > evaluationsAtStart) {
        appendExperimentSummary(evaluator.projectRoot(), "evolution_strategy", search.seed,
                               search.evaluationBudget, result.bestFitness, result.elapsedSeconds,
                               "Example-seeded blockwise antithetic ES; integer hyperparameters fixed");
    }
    return result;
}

}

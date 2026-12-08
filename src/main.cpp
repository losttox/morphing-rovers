#include "utils/evaluator_client.h"
#include "utils/timer.h"
#include "optimizer/random_search.h"
#include "optimizer/evolution_strategy.h"

#include <filesystem>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <locale>
#include <stdexcept>
#include <string>

using namespace std;

namespace {

struct Arguments {
    filesystem::path root = filesystem::current_path();
    string algorithm = "baseline";
    morphing::SearchOptions search;
    morphing::EvolutionOptions evolution;
};

Arguments parseArguments(int argc, char** argv) {
    Arguments arguments;
    for (int i = 1; i < argc; ++i) {
        const string option = argv[i];
        if (option == "--help" || option == "-h") {
            cout << "Usage: morphing_optimizer [--root PATH] [--algorithm baseline|random|es] "
                         "[--budget N] [--seed N] [--checkpoint-interval N] [--resume STATE] "
                         "[--mask-sigma FRACTION] [--network-sigma FRACTION] "
                         "[--adaptation-window N]\n";
            exit(0);
        }
        if (i + 1 >= argc) throw invalid_argument("Missing value after " + option);
        const string value = argv[++i];
        if (option == "--root") arguments.root = value;
        else if (option == "--algorithm") arguments.algorithm = value;
        else if (option == "--budget") arguments.search.evaluationBudget = stoull(value);
        else if (option == "--seed") arguments.search.seed = stoull(value);
        else if (option == "--checkpoint-interval") arguments.search.checkpointInterval = stoull(value);
        else if (option == "--resume") arguments.search.resumeState = value;
        else if (option == "--mask-sigma") arguments.evolution.maskSigmaFraction = stod(value);
        else if (option == "--network-sigma") arguments.evolution.networkSigmaFraction = stod(value);
        else if (option == "--adaptation-window") arguments.evolution.adaptationWindow = stoull(value);
        else throw invalid_argument("Unknown option: " + option);
    }
    if (arguments.algorithm != "baseline" && arguments.algorithm != "random" &&
        arguments.algorithm != "es") {
        throw invalid_argument("Algorithm must be 'baseline', 'random', or 'es'");
    }
    return arguments;
}

}

int main(int argc, char** argv) {
    try {
        const auto arguments = parseArguments(argc, argv);
        morphing::EvaluatorClient evaluator(arguments.root);
        cout.imbue(locale::classic());

        morphing::Timer timer;
        morphing::EvaluatedChromosome baseline = [&]() {
            if (arguments.algorithm == "baseline") {
                const auto evaluatedExample = evaluator.example();
                evaluator.save("official-example", evaluatedExample.chromosome,
                               evaluatedExample.fitness);
                return evaluatedExample;
            }
            try {
                return evaluator.load("official-example");
            } catch (const exception&) {
                const auto evaluatedExample = evaluator.example();
                evaluator.save("official-example", evaluatedExample.chromosome,
                               evaluatedExample.fitness);
                return evaluatedExample;
            }
        }();

        cout << setprecision(17);
        if (arguments.algorithm == "baseline") {
            cout << "algorithm: baseline\n"
                      << "variables: " << baseline.chromosome.size() << '\n'
                      << "fitness: " << baseline.fitness << '\n'
                      << "elapsed_seconds: " << timer.seconds() << '\n'
                      << "checkpoint: results/checkpoints/official-example.npz\n";
            return 0;
        }

        if (arguments.algorithm == "random") {
            morphing::RandomSearch search;
            const auto result = search.run(evaluator, baseline, arguments.search);
            cout << "algorithm: random_search\n"
                      << "seed: " << arguments.search.seed << '\n'
                      << "budget: " << arguments.search.evaluationBudget << '\n'
                      << "evaluations: " << result.evaluations << '\n'
                      << "best_fitness: " << result.bestFitness << '\n'
                      << "elapsed_seconds: " << result.elapsedSeconds << '\n';
        } else {
            auto evolutionOptions = arguments.evolution;
            evolutionOptions.search = arguments.search;
            morphing::EvolutionStrategy search;
            const auto result = search.run(evaluator, baseline, evolutionOptions);
            cout << "algorithm: evolution_strategy\n"
                      << "seed: " << arguments.search.seed << '\n'
                      << "budget: " << arguments.search.evaluationBudget << '\n'
                      << "evaluations: " << result.evaluations << '\n'
                      << "best_fitness: " << result.bestFitness << '\n'
                      << "elapsed_seconds: " << result.elapsedSeconds << '\n';
        }
        return 0;
    } catch (const exception& error) {
        cerr << "morphing optimizer: " << error.what() << '\n';
        return 1;
    }
}

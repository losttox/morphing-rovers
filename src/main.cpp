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

namespace {

struct Arguments {
    std::filesystem::path root = std::filesystem::current_path();
    std::string algorithm = "baseline";
    morphing::SearchOptions search;
    morphing::EvolutionOptions evolution;
};

Arguments parseArguments(int argc, char** argv) {
    Arguments arguments;
    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i];
        if (option == "--help" || option == "-h") {
            std::cout << "Usage: morphing_optimizer [--root PATH] [--algorithm baseline|random|es] "
                         "[--budget N] [--seed N] [--checkpoint-interval N] [--resume STATE] "
                         "[--mask-sigma FRACTION] [--network-sigma FRACTION] "
                         "[--adaptation-window N]\n";
            std::exit(0);
        }
        if (i + 1 >= argc) throw std::invalid_argument("Missing value after " + option);
        const std::string value = argv[++i];
        if (option == "--root") arguments.root = value;
        else if (option == "--algorithm") arguments.algorithm = value;
        else if (option == "--budget") arguments.search.evaluationBudget = std::stoull(value);
        else if (option == "--seed") arguments.search.seed = std::stoull(value);
        else if (option == "--checkpoint-interval") arguments.search.checkpointInterval = std::stoull(value);
        else if (option == "--resume") arguments.search.resumeState = value;
        else if (option == "--mask-sigma") arguments.evolution.maskSigmaFraction = std::stod(value);
        else if (option == "--network-sigma") arguments.evolution.networkSigmaFraction = std::stod(value);
        else if (option == "--adaptation-window") arguments.evolution.adaptationWindow = std::stoull(value);
        else throw std::invalid_argument("Unknown option: " + option);
    }
    if (arguments.algorithm != "baseline" && arguments.algorithm != "random" &&
        arguments.algorithm != "es") {
        throw std::invalid_argument("Algorithm must be 'baseline', 'random', or 'es'");
    }
    return arguments;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const auto arguments = parseArguments(argc, argv);
        morphing::EvaluatorClient evaluator(arguments.root);
        std::cout.imbue(std::locale::classic());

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
            } catch (const std::exception&) {
                const auto evaluatedExample = evaluator.example();
                evaluator.save("official-example", evaluatedExample.chromosome,
                               evaluatedExample.fitness);
                return evaluatedExample;
            }
        }();

        std::cout << std::setprecision(17);
        if (arguments.algorithm == "baseline") {
            std::cout << "algorithm: baseline\n"
                      << "variables: " << baseline.chromosome.size() << '\n'
                      << "fitness: " << baseline.fitness << '\n'
                      << "elapsed_seconds: " << timer.seconds() << '\n'
                      << "checkpoint: results/checkpoints/official-example.npz\n";
            return 0;
        }

        if (arguments.algorithm == "random") {
            morphing::RandomSearch search;
            const auto result = search.run(evaluator, baseline, arguments.search);
            std::cout << "algorithm: random_search\n"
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
            std::cout << "algorithm: evolution_strategy\n"
                      << "seed: " << arguments.search.seed << '\n'
                      << "budget: " << arguments.search.evaluationBudget << '\n'
                      << "evaluations: " << result.evaluations << '\n'
                      << "best_fitness: " << result.bestFitness << '\n'
                      << "elapsed_seconds: " << result.elapsedSeconds << '\n';
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "morphing optimizer: " << error.what() << '\n';
        return 1;
    }
}

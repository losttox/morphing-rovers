#include "utils/evaluator_client.h"
#include "utils/timer.h"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <locale>
#include <stdexcept>

int main(int argc, char** argv) {
    try {
        const std::filesystem::path projectRoot =
            argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::current_path();
        morphing::EvaluatorClient evaluator(projectRoot);
        std::cout.imbue(std::locale::classic());

        morphing::Timer timer;
        const auto baseline = evaluator.example();
        const double elapsed = timer.seconds();
        evaluator.save("official-example", baseline.chromosome, baseline.fitness);

        std::cout << std::setprecision(17)
                  << "variables: " << baseline.chromosome.size() << '\n'
                  << "fitness: " << baseline.fitness << '\n'
                  << "elapsed_seconds: " << elapsed << '\n'
                  << "checkpoint: results/checkpoints/official-example.npz\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "morphing optimizer: " << error.what() << '\n';
        return 1;
    }
}

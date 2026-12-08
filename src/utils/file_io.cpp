#include "utils/file_io.h"

#include <fstream>
#include <iomanip>
#include <locale>
#include <stdexcept>

namespace morphing {
namespace {

std::ofstream openAppend(const std::filesystem::path& path, const char* header) {
    std::filesystem::create_directories(path.parent_path());
    const bool needsHeader = !std::filesystem::exists(path) || std::filesystem::file_size(path) == 0;
    std::ofstream file(path, std::ios::out | std::ios::app);
    if (!file) throw std::runtime_error("Could not open results file: " + path.string());
    file.imbue(std::locale::classic());
    if (needsHeader) file << header << '\n';
    return file;
}

}  // namespace

void appendFitnessHistory(const std::filesystem::path& projectRoot,
                          const std::string& algorithm, std::uint64_t seed,
                          const HistoryPoint& point) {
    auto file = openAppend(projectRoot / "results" / "fitness_history.csv",
                           "algorithm,seed,evaluation,best_fitness,elapsed_seconds");
    file << algorithm << ',' << seed << ',' << point.evaluation << ','
         << std::setprecision(17) << point.bestFitness << ',' << point.elapsedSeconds << '\n';
    if (!file) throw std::runtime_error("Could not write fitness history");
}

void appendExperimentSummary(const std::filesystem::path& projectRoot,
                             const std::string& algorithm, std::uint64_t seed,
                             std::size_t evaluationBudget, double bestFitness,
                             double elapsedSeconds, const std::string& notes) {
    auto file = openAppend(projectRoot / "results" / "experiments.csv",
                           "algorithm,seed,evaluation_budget,best_fitness,elapsed_seconds,notes");
    file << algorithm << ',' << seed << ',' << evaluationBudget << ','
         << std::setprecision(17) << bestFitness << ',' << elapsedSeconds << ",\"";
    for (char character : notes) {
        if (character == '"') file << "\"\"";
        else if (character != '\r' && character != '\n') file << character;
    }
    file << "\"\n";
    if (!file) throw std::runtime_error("Could not write experiment summary");
}

}  // namespace morphing

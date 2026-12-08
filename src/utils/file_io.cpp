#include "utils/file_io.h"

#include <fstream>
#include <iomanip>
#include <locale>
#include <map>
#include <regex>
#include <stdexcept>
#include <string>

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

void saveOptimizerState(const std::filesystem::path& projectRoot, const std::string& name,
                        const OptimizerState& state) {
    if (!std::regex_match(name, std::regex("[A-Za-z0-9][A-Za-z0-9_.-]{0,127}"))) {
        throw std::invalid_argument("State name contains unsupported characters");
    }
    const auto directory = projectRoot / "results" / "checkpoints";
    std::filesystem::create_directories(directory);
    const auto destination = directory / (name + ".state");
    const auto temporary = directory / (name + ".state.tmp");
    std::ofstream file(temporary, std::ios::out | std::ios::trunc);
    file.imbue(std::locale::classic());
    if (!file) throw std::runtime_error("Could not write optimizer state: " + temporary.string());
    file << "MORPHING_STATE\t1\n"
         << "algorithm\t" << state.algorithm << '\n'
         << "checkpoint\t" << state.checkpointName << '\n'
         << "seed\t" << state.seed << '\n'
         << "evaluations\t" << state.evaluations << '\n'
         << "fitness\t" << std::setprecision(17) << state.bestFitness << '\n'
         << "elapsed\t" << state.elapsedSeconds << '\n'
         << "mask_sigma\t" << state.maskSigma << '\n'
         << "network_sigma\t" << state.networkSigma << '\n'
         << "mask_attempts\t" << state.maskAttempts << '\n'
         << "mask_successes\t" << state.maskSuccesses << '\n'
         << "network_attempts\t" << state.networkAttempts << '\n'
         << "network_successes\t" << state.networkSuccesses << '\n'
         << "next_block_mask\t" << (state.nextBlockMask ? 1 : 0) << '\n'
         << "random_state\t" << state.randomState << '\n';
    file.close();
    if (!file) throw std::runtime_error("Could not finish writing optimizer state");

    std::error_code error;
    std::filesystem::remove(destination, error);
    error.clear();
    std::filesystem::rename(temporary, destination, error);
    if (error) throw std::runtime_error("Could not replace optimizer state: " + error.message());
}

OptimizerState loadOptimizerState(const std::filesystem::path& projectRoot,
                                  const std::string& name) {
    if (!std::regex_match(name, std::regex("[A-Za-z0-9][A-Za-z0-9_.-]{0,127}"))) {
        throw std::invalid_argument("State name contains unsupported characters");
    }
    const auto path = projectRoot / "results" / "checkpoints" / (name + ".state");
    std::ifstream file(path);
    file.imbue(std::locale::classic());
    if (!file) throw std::runtime_error("Could not read optimizer state: " + path.string());
    std::string line;
    if (!std::getline(file, line) || line != "MORPHING_STATE\t1") {
        throw std::runtime_error("Unsupported optimizer state file format");
    }
    std::map<std::string, std::string> fields;
    while (std::getline(file, line)) {
        const auto separator = line.find('\t');
        if (separator == std::string::npos) throw std::runtime_error("Malformed optimizer state line");
        fields[line.substr(0, separator)] = line.substr(separator + 1);
    }
    const auto get = [&fields](const std::string& key) -> const std::string& {
        const auto found = fields.find(key);
        if (found == fields.end()) throw std::runtime_error("Missing checkpoint field: " + key);
        return found->second;
    };
    const auto integer = [&get](const std::string& key) { return std::stoull(get(key)); };
    const auto real = [&get](const std::string& key) { return std::stod(get(key)); };

    OptimizerState state;
    state.algorithm = get("algorithm");
    state.checkpointName = get("checkpoint");
    state.seed = integer("seed");
    state.evaluations = integer("evaluations");
    state.bestFitness = real("fitness");
    state.elapsedSeconds = real("elapsed");
    state.maskSigma = real("mask_sigma");
    state.networkSigma = real("network_sigma");
    state.maskAttempts = integer("mask_attempts");
    state.maskSuccesses = integer("mask_successes");
    state.networkAttempts = integer("network_attempts");
    state.networkSuccesses = integer("network_successes");
    state.nextBlockMask = integer("next_block_mask") != 0;
    state.randomState = get("random_state");
    return state;
}

}  // namespace morphing

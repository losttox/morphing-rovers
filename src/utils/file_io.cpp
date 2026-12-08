#include "utils/file_io.h"

#include <fstream>
#include <iomanip>
#include <locale>
#include <map>
#include <regex>
#include <stdexcept>
#include <string>

using namespace std;

namespace morphing {
namespace {

ofstream openAppend(const filesystem::path& path, const char* header) {
    filesystem::create_directories(path.parent_path());
    const bool needsHeader = !filesystem::exists(path) || filesystem::file_size(path) == 0;
    ofstream file(path, ios::out | ios::app);
    if (!file) throw runtime_error("Could not open results file: " + path.string());
    file.imbue(locale::classic());
    if (needsHeader) file << header << '\n';
    return file;
}

}

void appendFitnessHistory(const filesystem::path& projectRoot,
                          const string& algorithm, uint64_t seed,
                          const HistoryPoint& point) {
    auto file = openAppend(projectRoot / "results" / "fitness_history.csv",
                           "algorithm,seed,evaluation,best_fitness,elapsed_seconds");
    file << algorithm << ',' << seed << ',' << point.evaluation << ','
         << setprecision(17) << point.bestFitness << ',' << point.elapsedSeconds << '\n';
    if (!file) throw runtime_error("Could not write fitness history");
}

void appendExperimentSummary(const filesystem::path& projectRoot,
                             const string& algorithm, uint64_t seed,
                             size_t evaluationBudget, double bestFitness,
                             double elapsedSeconds, const string& notes) {
    auto file = openAppend(projectRoot / "results" / "experiments.csv",
                           "algorithm,seed,evaluation_budget,best_fitness,elapsed_seconds,notes");
    file << algorithm << ',' << seed << ',' << evaluationBudget << ','
         << setprecision(17) << bestFitness << ',' << elapsedSeconds << ",\"";
    for (char character : notes) {
        if (character == '"') file << "\"\"";
        else if (character != '\r' && character != '\n') file << character;
    }
    file << "\"\n";
    if (!file) throw runtime_error("Could not write experiment summary");
}

void saveOptimizerState(const filesystem::path& projectRoot, const string& name,
                        const OptimizerState& state) {
    if (!regex_match(name, regex("[A-Za-z0-9][A-Za-z0-9_.-]{0,127}"))) {
        throw invalid_argument("State name contains unsupported characters");
    }
    const auto directory = projectRoot / "results" / "checkpoints";
    filesystem::create_directories(directory);
    const auto destination = directory / (name + ".state");
    const auto temporary = directory / (name + ".state.tmp");
    ofstream file(temporary, ios::out | ios::trunc);
    file.imbue(locale::classic());
    if (!file) throw runtime_error("Could not write optimizer state: " + temporary.string());
    file << "MORPHING_STATE\t1\n"
         << "algorithm\t" << state.algorithm << '\n'
         << "checkpoint\t" << state.checkpointName << '\n'
         << "seed\t" << state.seed << '\n'
         << "evaluations\t" << state.evaluations << '\n'
         << "fitness\t" << setprecision(17) << state.bestFitness << '\n'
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
    if (!file) throw runtime_error("Could not finish writing optimizer state");

    error_code error;
    filesystem::remove(destination, error);
    error.clear();
    filesystem::rename(temporary, destination, error);
    if (error) throw runtime_error("Could not replace optimizer state: " + error.message());
}

OptimizerState loadOptimizerState(const filesystem::path& projectRoot,
                                  const string& name) {
    if (!regex_match(name, regex("[A-Za-z0-9][A-Za-z0-9_.-]{0,127}"))) {
        throw invalid_argument("State name contains unsupported characters");
    }
    const auto path = projectRoot / "results" / "checkpoints" / (name + ".state");
    ifstream file(path);
    file.imbue(locale::classic());
    if (!file) throw runtime_error("Could not read optimizer state: " + path.string());
    string line;
    if (!getline(file, line) || line != "MORPHING_STATE\t1") {
        throw runtime_error("Unsupported optimizer state file format");
    }
    map<string, string> fields;
    while (getline(file, line)) {
        const auto separator = line.find('\t');
        if (separator == string::npos) throw runtime_error("Malformed optimizer state line");
        fields[line.substr(0, separator)] = line.substr(separator + 1);
    }
    const auto get = [&fields](const string& key) -> const string& {
        const auto found = fields.find(key);
        if (found == fields.end()) throw runtime_error("Missing checkpoint field: " + key);
        return found->second;
    };
    const auto integer = [&get](const string& key) { return stoull(get(key)); };
    const auto real = [&get](const string& key) { return stod(get(key)); };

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

}

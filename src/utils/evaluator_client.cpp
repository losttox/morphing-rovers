#include "utils/evaluator_client.h"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace morphing {
namespace {

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        const auto separator = line.find('\t', start);
        if (separator == std::string::npos) {
            fields.emplace_back(line.substr(start));
            break;
        }
        fields.emplace_back(line.substr(start, separator - start));
        start = separator + 1;
    }
    return fields;
}

std::vector<double> parseCsv(const std::string& text, std::size_t expected) {
    std::vector<double> values;
    values.reserve(expected);
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    std::string item;
    while (std::getline(input, item, ',')) {
        std::size_t used = 0;
        double value = 0.0;
        try {
            value = std::stod(item, &used);
        } catch (const std::exception&) {
            throw std::runtime_error("Python bridge returned a non-numeric chromosome value");
        }
        if (used != item.size() || !std::isfinite(value)) {
            throw std::runtime_error("Python bridge returned an invalid chromosome value");
        }
        values.push_back(value);
    }
    if (values.size() != expected) {
        throw std::runtime_error("Python bridge returned the wrong chromosome length");
    }
    return values;
}

std::string csv(const Chromosome& chromosome) {
    std::ostringstream output;
    output.imbue(std::locale::classic());
    output << std::setprecision(17);
    const auto& values = chromosome.values();
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) output << ',';
        output << values[i];
    }
    return output.str();
}

double parseFitness(const std::string& field) {
    std::size_t used = 0;
    double value = 0.0;
    try {
        value = std::stod(field, &used);
    } catch (const std::exception&) {
        throw std::runtime_error("Python bridge returned an invalid fitness");
    }
    if (used != field.size() || !std::isfinite(value)) {
        throw std::runtime_error("Python bridge returned a non-finite fitness");
    }
    return value;
}

void ensureOk(const std::vector<std::string>& fields, const std::string& responseType,
              std::uint64_t requestId) {
    if (fields.size() >= 4 && fields[0] == "RESULT" && fields[1] == std::to_string(requestId) &&
        fields[2] == "ERR") {
        throw std::runtime_error("Evaluator error: " + fields[3]);
    }
    if (fields.size() < 3 || fields[0] != responseType ||
        fields[1] != std::to_string(requestId) || fields[2] != "OK") {
        throw std::runtime_error("Unexpected response from Python evaluator");
    }
}

}  // namespace

struct EvaluatorClient::Process {
#ifdef _WIN32
    HANDLE input = INVALID_HANDLE_VALUE;
    HANDLE output = INVALID_HANDLE_VALUE;
    HANDLE process = nullptr;
#else
    int input = -1;
    int output = -1;
    pid_t process = -1;
#endif
    std::string buffered;

    Process(const std::filesystem::path& projectRoot) {
#ifdef _WIN32
        SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
        HANDLE childOutput = nullptr;
        HANDLE childInput = nullptr;
        if (!CreatePipe(&output, &childOutput, &security, 0) ||
            !SetHandleInformation(output, HANDLE_FLAG_INHERIT, 0) ||
            !CreatePipe(&childInput, &input, &security, 0) ||
            !SetHandleInformation(input, HANDLE_FLAG_INHERIT, 0)) {
            closeHandles(childOutput, childInput);
            if (input != INVALID_HANDLE_VALUE) CloseHandle(input);
            if (output != INVALID_HANDLE_VALUE) CloseHandle(output);
            throw std::runtime_error("Could not create evaluator pipes");
        }

        const auto python = projectRoot / ".venv" / "Scripts" / "python.exe";
        const auto script = projectRoot / "evaluator" / "evaluate.py";
        if (!std::filesystem::exists(python) || !std::filesystem::exists(script)) {
            closeHandles(childOutput, childInput);
            CloseHandle(input);
            CloseHandle(output);
            throw std::runtime_error("Python venv or evaluator script is missing");
        }
        std::wstring command = L"\"" + python.wstring() + L"\" -u \"" + script.wstring() + L"\"";
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = childInput;
        startup.hStdOutput = childOutput;
        startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
        PROCESS_INFORMATION info{};
        if (!CreateProcessW(python.c_str(), command.data(), nullptr, nullptr, TRUE,
                            CREATE_NO_WINDOW, nullptr, projectRoot.c_str(), &startup, &info)) {
            closeHandles(childOutput, childInput);
            CloseHandle(input);
            CloseHandle(output);
            throw std::runtime_error("Could not start the Python evaluator process");
        }
        CloseHandle(childOutput);
        CloseHandle(childInput);
        CloseHandle(info.hThread);
        process = info.hProcess;
#else
        int toChild[2] = {-1, -1};
        int fromChild[2] = {-1, -1};
        if (pipe(toChild) != 0 || pipe(fromChild) != 0) {
            throw std::runtime_error("Could not create evaluator pipes");
        }
        process = fork();
        if (process < 0) {
            throw std::runtime_error("Could not fork the Python evaluator process");
        }
        if (process == 0) {
            dup2(toChild[0], STDIN_FILENO);
            dup2(fromChild[1], STDOUT_FILENO);
            close(toChild[0]); close(toChild[1]);
            close(fromChild[0]); close(fromChild[1]);
            const auto python = projectRoot / ".venv" / "bin" / "python";
            const auto script = projectRoot / "evaluator" / "evaluate.py";
            execl(python.c_str(), python.c_str(), "-u", script.c_str(), nullptr);
            _exit(127);
        }
        close(toChild[0]);
        close(fromChild[1]);
        input = toChild[1];
        output = fromChild[0];
#endif
    }

    ~Process() { closeAll(); }

#ifdef _WIN32
    static void closeHandles(HANDLE& first, HANDLE& second) {
        if (first) { CloseHandle(first); first = nullptr; }
        if (second) { CloseHandle(second); second = nullptr; }
    }
#endif

    void writeLine(const std::string& line) {
        const std::string payload = line + "\n";
        std::size_t offset = 0;
        while (offset < payload.size()) {
#ifdef _WIN32
            DWORD written = 0;
            const DWORD amount = static_cast<DWORD>(std::min<std::size_t>(payload.size() - offset, 1u << 20));
            if (!WriteFile(input, payload.data() + offset, amount, &written, nullptr) || written == 0) {
                throw std::runtime_error("Could not write to the Python evaluator");
            }
            offset += written;
#else
            const auto written = write(input, payload.data() + offset, payload.size() - offset);
            if (written <= 0) throw std::runtime_error("Could not write to the Python evaluator");
            offset += static_cast<std::size_t>(written);
#endif
        }
    }

    std::string readLine() {
        while (true) {
            const auto newline = buffered.find('\n');
            if (newline != std::string::npos) {
                std::string line = buffered.substr(0, newline);
                buffered.erase(0, newline + 1);
                if (!line.empty() && line.back() == '\r') line.pop_back();
                return line;
            }
            char chunk[8192];
#ifdef _WIN32
            DWORD received = 0;
            if (!ReadFile(output, chunk, sizeof(chunk), &received, nullptr) || received == 0) {
                throw std::runtime_error("Python evaluator closed its output unexpectedly");
            }
            buffered.append(chunk, received);
#else
            const auto received = read(output, chunk, sizeof(chunk));
            if (received <= 0) throw std::runtime_error("Python evaluator closed its output unexpectedly");
            buffered.append(chunk, static_cast<std::size_t>(received));
#endif
        }
    }

    void closeAll() noexcept {
#ifdef _WIN32
        if (input != INVALID_HANDLE_VALUE) CloseHandle(input);
        if (output != INVALID_HANDLE_VALUE) CloseHandle(output);
        if (process) {
            WaitForSingleObject(process, 5000);
            CloseHandle(process);
        }
#else
        if (input >= 0) close(input);
        if (output >= 0) close(output);
        if (process > 0) {
            int status = 0;
            waitpid(process, &status, 0);
        }
#endif
    }
};

EvaluatorClient::EvaluatorClient(const std::filesystem::path& projectRoot)
    : projectRoot_(std::filesystem::absolute(projectRoot)),
      process_(std::make_unique<Process>(projectRoot_)) {
    const auto id = nextId();
    const auto response = splitTabs(request("INFO\t" + std::to_string(id)));
    ensureOk(response, "BOUNDS", id);
    if (response.size() != 7) throw std::runtime_error("Python bridge returned malformed bounds");
    const auto count = static_cast<std::size_t>(std::stoull(response[3]));
    bounds_.integerCount = static_cast<std::size_t>(std::stoull(response[4]));
    bounds_.lower = parseCsv(response[5], count);
    bounds_.upper = parseCsv(response[6], count);
    bounds_.validate();
}

EvaluatorClient::~EvaluatorClient() { stop(); }

std::string EvaluatorClient::request(const std::string& line) {
    if (!process_) throw std::runtime_error("Evaluator process is not running");
    process_->writeLine(line);
    return process_->readLine();
}

EvaluatedChromosome EvaluatorClient::example() {
    const auto id = nextId();
    const auto response = splitTabs(request("EXAMPLE\t" + std::to_string(id)));
    ensureOk(response, "CHROMOSOME", id);
    if (response.size() != 6) throw std::runtime_error("Python bridge returned malformed example");
    const auto count = static_cast<std::size_t>(std::stoull(response[4]));
    if (count != bounds_.lower.size()) throw std::runtime_error("Example chromosome length is incorrect");
    Chromosome chromosome(parseCsv(response[5], count));
    chromosome.validate(bounds_);
    return {std::move(chromosome), parseFitness(response[3])};
}

double EvaluatorClient::evaluate(const Chromosome& chromosome) {
    chromosome.validate(bounds_);
    const auto id = nextId();
    const auto line = "EVALUATE\t" + std::to_string(id) + "\t" +
                      std::to_string(chromosome.size()) + "\t" + csv(chromosome);
    const auto response = splitTabs(request(line));
    ensureOk(response, "RESULT", id);
    if (response.size() != 4) throw std::runtime_error("Python bridge returned malformed fitness");
    return parseFitness(response[3]);
}

void EvaluatorClient::save(const std::string& name, const Chromosome& chromosome, double fitness) {
    chromosome.validate(bounds_);
    const auto id = nextId();
    std::ostringstream score;
    score.imbue(std::locale::classic());
    score << std::setprecision(17) << fitness;
    const auto line = "SAVE\t" + std::to_string(id) + "\t" + name + "\t" + score.str() + "\t" +
                      std::to_string(chromosome.size()) + "\t" + csv(chromosome);
    const auto response = splitTabs(request(line));
    ensureOk(response, "RESULT", id);
    if (response.size() != 4) throw std::runtime_error("Python bridge returned malformed save response");
}

EvaluatedChromosome EvaluatorClient::load(const std::string& name) {
    const auto id = nextId();
    const auto response = splitTabs(request("LOAD\t" + std::to_string(id) + "\t" + name));
    ensureOk(response, "CHROMOSOME", id);
    if (response.size() != 6) throw std::runtime_error("Python bridge returned malformed checkpoint");
    const auto count = static_cast<std::size_t>(std::stoull(response[4]));
    if (count != bounds_.lower.size()) throw std::runtime_error("Checkpoint chromosome length is incorrect");
    Chromosome chromosome(parseCsv(response[5], count));
    chromosome.validate(bounds_);
    return {std::move(chromosome), parseFitness(response[3])};
}

void EvaluatorClient::stop() {
    if (!process_) return;
    try {
        const auto id = nextId();
        const auto response = splitTabs(request("QUIT\t" + std::to_string(id)));
        ensureOk(response, "RESULT", id);
    } catch (...) {
        // Process cleanup still runs if the bridge has already exited.
    }
    process_.reset();
}

}  // namespace morphing

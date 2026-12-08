#pragma once

#include "core/chromosome.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

using namespace std;

namespace morphing {

struct EvaluatedChromosome {
    Chromosome chromosome;
    double fitness;
};

class EvaluatorClient {
public:
    explicit EvaluatorClient(const filesystem::path& projectRoot);
    ~EvaluatorClient();

    EvaluatorClient(const EvaluatorClient&) = delete;
    EvaluatorClient& operator=(const EvaluatorClient&) = delete;

    const ProblemBounds& bounds() const noexcept { return bounds_; }
    const filesystem::path& projectRoot() const noexcept { return projectRoot_; }
    EvaluatedChromosome example();
    double evaluate(const Chromosome& chromosome);
    void save(const string& name, const Chromosome& chromosome, double fitness);
    EvaluatedChromosome load(const string& name);
    void stop();

private:
    struct Process;
    filesystem::path projectRoot_;
    unique_ptr<Process> process_;
    ProblemBounds bounds_;
    uint64_t nextRequestId_ = 1;

    string request(const string& line);
    uint64_t nextId() noexcept { return nextRequestId_++; }
};

}

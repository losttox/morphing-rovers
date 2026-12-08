#pragma once

#include "core/chromosome.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

namespace morphing {

struct EvaluatedChromosome {
    Chromosome chromosome;
    double fitness;
};

class EvaluatorClient {
public:
    explicit EvaluatorClient(const std::filesystem::path& projectRoot);
    ~EvaluatorClient();

    EvaluatorClient(const EvaluatorClient&) = delete;
    EvaluatorClient& operator=(const EvaluatorClient&) = delete;

    const ProblemBounds& bounds() const noexcept { return bounds_; }
    const std::filesystem::path& projectRoot() const noexcept { return projectRoot_; }
    EvaluatedChromosome example();
    double evaluate(const Chromosome& chromosome);
    void save(const std::string& name, const Chromosome& chromosome, double fitness);
    EvaluatedChromosome load(const std::string& name);
    void stop();

private:
    struct Process;
    std::filesystem::path projectRoot_;
    std::unique_ptr<Process> process_;
    ProblemBounds bounds_;
    std::uint64_t nextRequestId_ = 1;

    std::string request(const std::string& line);
    std::uint64_t nextId() noexcept { return nextRequestId_++; }
};

}  // namespace morphing

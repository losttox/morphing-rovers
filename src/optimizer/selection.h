#pragma once

namespace morphing {

// Fitness is minimized. Invalid values are never promoted to an incumbent.
bool isBetterFitness(double candidate, double incumbent) noexcept;

}  // namespace morphing

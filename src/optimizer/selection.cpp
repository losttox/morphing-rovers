#include "optimizer/selection.h"

#include <cmath>

namespace morphing {

bool isBetterFitness(double candidate, double incumbent) noexcept {
    return std::isfinite(candidate) && (!std::isfinite(incumbent) || candidate < incumbent);
}

}  // namespace morphing

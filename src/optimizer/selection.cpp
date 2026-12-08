#include "optimizer/selection.h"

#include <cmath>

namespace morphing {

using namespace std;

bool isBetterFitness(double candidate, double incumbent) noexcept {
    return isfinite(candidate) && (!isfinite(incumbent) || candidate < incumbent);
}

}

#include "optimizer/selection.h"

#include <cmath>

using namespace std;

namespace morphing {

bool isBetterFitness(double candidate, double incumbent) noexcept {
    return isfinite(candidate) && (!isfinite(incumbent) || candidate < incumbent);
}

}

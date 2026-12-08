#include "optimizer/selection.h"

#include <cassert>
#include <limits>

using namespace std;

int main() {
    using morphing::isBetterFitness;
    assert(isBetterFitness(1.0, 2.0));
    assert(!isBetterFitness(2.0, 1.0));
    assert(!isBetterFitness(numeric_limits<double>::quiet_NaN(), 1.0));
    assert(isBetterFitness(1.0, numeric_limits<double>::infinity()));
    return 0;
}

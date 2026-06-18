#pragma once
#include "instance.hpp"
#include <cstdint>

// Random instance generator following the scheme used in the reference paper:
//   a_j, b_j ~ U[1, 50]   and   d_j ~ U[25, 15 * n].
namespace gen {

struct Params {
    int n = 20;
    long long aMin = 1,  aMax = 50;
    long long bMin = 1,  bMax = 50;
    long long ddMin = 25;     // lower bound of the due-date interval
    long long ddFactor = 15;  // upper bound is ddFactor * n
    uint64_t seed = 12345;
};

Instance random(const Params& p);

}  // namespace gen

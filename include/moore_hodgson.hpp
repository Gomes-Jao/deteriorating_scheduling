#pragma once
#include "instance.hpp"
#include "solution.hpp"

// Moore-Hodgson algorithm (O(n log n)).
// Optimal for minimizing the *number* of tardy jobs; here it is used as a fast
// heuristic / initial upper bound for the *weighted* problem. Its returned
// makespan is computed by honest simulation of the produced sequence.
namespace heuristic {

Solution mooreHodgson(const Instance& inst);

}  // namespace heuristic

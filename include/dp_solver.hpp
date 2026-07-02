#pragma once
#include "instance.hpp"
#include "solution.hpp"

// Exact pseudo-polynomial dynamic programming.
//
// Key idea: minimizing C_max = sum(a_j) + sum_{late} b_j is equivalent to
// minimizing the total weighted number of tardy jobs 1 || sum w_j U_j, with
// processing times p_j = a_j, weights w_j = b_j and the same due dates d_j.
// Late jobs are pushed to the end; on-time jobs are sequenced in EDD order.
//
// The DP processes jobs in EDD order and, for every reachable completion time
// t of the accepted (on-time) set, keeps the maximum achievable on-time weight.
// Complexity: O(n * sum(a_j)) time, O(sum(a_j)) memory (O(n * sum(a_j)) if the
// schedule is reconstructed).
namespace dp {

// Full solve. If reconstruct == true, the optimal sequence / on-time / tardy
// sets are recovered (uses O(n * sum(a_j)) memory for the decision table).
Solution solve(const Instance& inst, bool reconstruct = true);

// Objective-only solve, O(sum(a_j)) memory. Returns the optimal makespan.
long long solveMakespan(const Instance& inst);

}  // namespace dp

#pragma once
#include "instance.hpp"
#include "solution.hpp"

// Hybrid method: Moore-Hodgson seed + local search.
//
// Plain Moore-Hodgson minimizes the *number* of late jobs, ignoring the
// penalties b_j, so it can leave a high-penalty job late just because it is
// long. This method starts from the Moore-Hodgson on-time set and then performs
// a local search directly on the on-time / late partition:
//   (1) add any late job that can be admitted while staying EDD-feasible;
//   (2) weight-improving 1-for-1 swaps: evict an on-time job to admit a late
//       job with a strictly larger penalty, when feasibility is preserved.
// Each accepted move strictly increases the on-time penalty weight (equivalently
// lowers the makespan), so the search terminates at a local optimum that is
// never worse than Moore-Hodgson and usually much closer to the DP optimum.
namespace hybrid {

Solution mhLocalSearch(const Instance& inst);

}  // namespace hybrid

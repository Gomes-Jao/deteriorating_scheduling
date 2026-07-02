#pragma once
#include "instance.hpp"
#include "solution.hpp"
#include <vector>

// Simulate a full job sequence under the true deterioration rule and return
// the resulting Solution (honest makespan plus the actual on-time/late split).
// This is the ground-truth evaluator: it makes no assumption about which jobs
// deteriorate, it simply applies the rule p_j = a_j + u_j b_j step by step.
Solution evaluate(const Instance& inst, const std::vector<int>& sequence);

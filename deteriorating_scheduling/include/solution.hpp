#pragma once
#include <vector>

// A solution / schedule for an Instance.
struct Solution {
    long long makespan = 0;       // C_max
    long long onTimeWeight = 0;   // sum of b_j over on-time jobs
    long long tardyWeight = 0;    // sum of b_j over deteriorated (late) jobs
    std::vector<int> sequence;    // job indices (0-based) in processing order
    std::vector<int> onTime;      // jobs completed on time (no deterioration)
    std::vector<int> tardy;       // jobs that deteriorate
    bool reconstructed = false;   // whether sequence/onTime/tardy were filled
};

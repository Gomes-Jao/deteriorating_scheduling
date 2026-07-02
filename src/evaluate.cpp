#include "evaluate.hpp"

Solution evaluate(const Instance& inst, const std::vector<int>& sequence) {
    Solution sol;
    sol.sequence = sequence;
    long long t = 0, tardyW = 0;
    for (int j : sequence) {
        long long basicCompletion = t + inst.a[j];
        if (basicCompletion > inst.d[j]) {  // job deteriorates
            t = t + inst.a[j] + inst.b[j];
            tardyW += inst.b[j];
            sol.tardy.push_back(j);
        } else {                            // job is on time
            t += inst.a[j];
            sol.onTime.push_back(j);
        }
    }
    sol.makespan = t;
    sol.tardyWeight = tardyW;
    sol.onTimeWeight = inst.sumB() - tardyW;
    sol.reconstructed = true;
    return sol;
}

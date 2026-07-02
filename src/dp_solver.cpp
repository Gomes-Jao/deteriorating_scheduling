#include "dp_solver.hpp"
#include <algorithm>
#include <climits>
#include <numeric>
#include <vector>

namespace {

const long long NEG = LLONG_MIN / 4;  // "unreachable" sentinel (safe for +b)

// Earliest-due-date order (stable, tie-break by original index).
std::vector<int> eddOrder(const Instance& inst) {
    std::vector<int> ord(inst.n);
    std::iota(ord.begin(), ord.end(), 0);
    std::stable_sort(ord.begin(), ord.end(),
                     [&](int i, int j) { return inst.d[i] < inst.d[j]; });
    return ord;
}

}  // namespace

namespace dp {

long long solveMakespan(const Instance& inst) {
    if (inst.n == 0) return 0;
    const std::vector<int> ord = eddOrder(inst);
    const long long T = inst.sumA();

    // f[t] = max on-time weight achievable with an EDD-feasible accepted set
    //        whose total basic processing time is exactly t.
    std::vector<long long> f(T + 1, NEG);
    f[0] = 0;

    for (int s = 0; s < inst.n; ++s) {
        const int j = ord[s];
        const long long aj = inst.a[j], bj = inst.b[j], dj = inst.d[j];
        // 0/1-knapsack style in-place update, iterating t downward.
        for (long long t = T; t >= aj; --t) {
            if (t <= dj && f[t - aj] > NEG) {            // accepting j keeps it on time
                const long long cand = f[t - aj] + bj;
                if (cand > f[t]) f[t] = cand;
            }
        }
    }

    long long best = 0;
    for (long long t = 0; t <= T; ++t) best = std::max(best, f[t]);
    return inst.sumA() + (inst.sumB() - best);  // = sumA + minimal tardy penalty
}

Solution solve(const Instance& inst, bool reconstruct) {
    Solution sol;
    if (inst.n == 0) { sol.reconstructed = true; return sol; }

    const std::vector<int> ord = eddOrder(inst);
    const long long T = inst.sumA();

    std::vector<long long> f(T + 1, NEG);
    f[0] = 0;

    // took[s][t] == 1  <=>  reaching state t after step s used the "accept job
    // ord[s]" transition (i.e. the job was put on time).
    std::vector<std::vector<char>> took;
    if (reconstruct) took.assign(inst.n, std::vector<char>(T + 1, 0));

    for (int s = 0; s < inst.n; ++s) {
        const int j = ord[s];
        const long long aj = inst.a[j], bj = inst.b[j], dj = inst.d[j];
        for (long long t = T; t >= aj; --t) {
            if (t <= dj && f[t - aj] > NEG) {
                const long long cand = f[t - aj] + bj;
                if (cand > f[t]) {
                    f[t] = cand;
                    if (reconstruct) took[s][t] = 1;
                }
            }
        }
    }

    long long best = 0, bestT = 0;
    for (long long t = 0; t <= T; ++t)
        if (f[t] > best) { best = f[t]; bestT = t; }

    sol.onTimeWeight = best;
    sol.tardyWeight = inst.sumB() - best;
    sol.makespan = inst.sumA() + sol.tardyWeight;

    if (reconstruct) {
        std::vector<int> onTimeEdd, tardy;
        long long t = bestT;
        for (int s = inst.n - 1; s >= 0; --s) {
            const int j = ord[s];
            if (t >= 0 && t <= T && took[s][t] == 1) {  // job was on time
                onTimeEdd.push_back(j);
                t -= inst.a[j];
            } else {                                    // job was tardy
                tardy.push_back(j);
            }
        }
        std::reverse(onTimeEdd.begin(), onTimeEdd.end());  // restore EDD order
        std::reverse(tardy.begin(), tardy.end());
        sol.onTime = onTimeEdd;
        sol.tardy = tardy;
        sol.sequence = onTimeEdd;  // on-time jobs first (EDD) ...
        sol.sequence.insert(sol.sequence.end(), tardy.begin(), tardy.end());  // ... late last
        sol.reconstructed = true;
    }
    return sol;
}

}  // namespace dp

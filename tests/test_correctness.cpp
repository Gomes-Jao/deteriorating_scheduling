// Randomized correctness test: compares the DP optimum against an exhaustive
// brute-force search over all permutations on small instances, and checks that
// the reconstructed sequences reproduce their reported makespans.
#include <algorithm>
#include <climits>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

#include "dp_solver.hpp"
#include "evaluate.hpp"
#include "instance.hpp"
#include "moore_hodgson.hpp"

static long long bruteForce(const Instance& inst) {
    std::vector<int> perm(inst.n);
    std::iota(perm.begin(), perm.end(), 0);
    long long best = LLONG_MAX;
    do {
        best = std::min(best, evaluate(inst, perm).makespan);
    } while (std::next_permutation(perm.begin(), perm.end()));
    return best;
}

int main() {
    std::mt19937_64 rng(2024);
    const int trials = 3000;
    int failures = 0;

    for (int tr = 0; tr < trials; ++tr) {
        const int n = 1 + static_cast<int>(rng() % 7);  // 1..7 jobs
        std::uniform_int_distribution<long long> da(1, 20), db(1, 20), dd(1, 60);
        std::vector<long long> a(n), b(n), d(n);
        for (int i = 0; i < n; ++i) { a[i] = da(rng); b[i] = db(rng); d[i] = dd(rng); }
        const Instance inst(a, b, d);

        const long long bf = bruteForce(inst);
        const Solution dpSol = dp::solve(inst, true);

        // (1) DP objective must equal the exhaustive optimum.
        if (dpSol.makespan != bf) {
            ++failures;
            std::cerr << "OBJ mismatch (n=" << n << "): dp=" << dpSol.makespan
                      << " brute=" << bf << "\n";
            continue;
        }
        // (2) The reconstructed sequence must really achieve that makespan.
        if (evaluate(inst, dpSol.sequence).makespan != dpSol.makespan) {
            ++failures;
            std::cerr << "SEQ mismatch (n=" << n << ")\n";
            continue;
        }
        // (3) The heuristic must be feasible and never beat the optimum.
        const Solution h = heuristic::mooreHodgson(inst);
        if (evaluate(inst, h.sequence).makespan != h.makespan || h.makespan < bf) {
            ++failures;
            std::cerr << "HEUR issue (n=" << n << ")\n";
            continue;
        }
    }

    if (failures == 0) {
        std::cout << "All " << trials << " randomized tests passed.\n";
        return 0;
    }
    std::cout << failures << " / " << trials << " tests FAILED.\n";
    return 1;
}

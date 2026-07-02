#include "hybrid.hpp"
#include "evaluate.hpp"
#include "moore_hodgson.hpp"

#include <algorithm>
#include <numeric>
#include <vector>

namespace hybrid {
namespace {

std::vector<int> eddOrder(const Instance& inst) {
    std::vector<int> ord(inst.n);
    std::iota(ord.begin(), ord.end(), 0);
    std::stable_sort(ord.begin(), ord.end(),
                     [&](int i, int j) { return inst.d[i] < inst.d[j]; });
    return ord;
}

// Is the current on-time set feasible? (EDD order, each job completes by d_j.)
bool feasible(const Instance& inst, const std::vector<int>& ord,
              const std::vector<char>& on) {
    long long t = 0;
    for (int j : ord)
        if (on[j]) {
            t += inst.a[j];
            if (t > inst.d[j]) return false;
        }
    return true;
}

}  // namespace

Solution mhLocalSearch(const Instance& inst) {
    const int n = inst.n;
    if (n == 0) { Solution s; s.reconstructed = true; return s; }

    const std::vector<int> ord = eddOrder(inst);

    // Seed: Moore-Hodgson on-time set.
    std::vector<char> on(n, 0);
    for (int j : heuristic::mooreHodgson(inst).onTime) on[j] = 1;

    bool improved = true;
    while (improved) {
        improved = false;

        // (1) Admit any late job that keeps the whole set feasible.
        for (int j : ord)
            if (!on[j]) {
                on[j] = 1;
                if (feasible(inst, ord, on)) improved = true;
                else on[j] = 0;
            }

        // (2) Weight-improving 1-for-1 swaps. Try high-penalty late jobs first.
        std::vector<int> late;
        for (int j = 0; j < n; ++j)
            if (!on[j]) late.push_back(j);
        std::sort(late.begin(), late.end(),
                  [&](int a, int b) { return inst.b[a] > inst.b[b]; });

        for (int j : late) {
            if (on[j]) continue;  // already admitted above
            // Evict candidate: the on-time job with the largest a among those
            // whose penalty is strictly smaller than b_j (so the swap raises
            // the total on-time weight).
            int evict = -1;
            for (int i = 0; i < n; ++i)
                if (on[i] && inst.b[i] < inst.b[j])
                    if (evict < 0 || inst.a[i] > inst.a[evict]) evict = i;
            if (evict < 0) continue;

            on[evict] = 0;
            on[j] = 1;
            if (feasible(inst, ord, on)) improved = true;
            else { on[evict] = 1; on[j] = 0; }  // revert
        }
    }

    // Build the schedule: on-time jobs (EDD) first, late jobs last.
    std::vector<int> seq;
    for (int j : ord) if (on[j]) seq.push_back(j);
    for (int j : ord) if (!on[j]) seq.push_back(j);
    return evaluate(inst, seq);
}

}  // namespace hybrid

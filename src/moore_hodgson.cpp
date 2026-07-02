#include "moore_hodgson.hpp"
#include "evaluate.hpp"
#include <algorithm>
#include <numeric>
#include <vector>

namespace heuristic {

Solution mooreHodgson(const Instance& inst) {
    std::vector<int> ord(inst.n);
    std::iota(ord.begin(), ord.end(), 0);
    std::stable_sort(ord.begin(), ord.end(),
                     [&](int i, int j) { return inst.d[i] < inst.d[j]; });

    std::vector<int> accepted;  // kept in EDD order
    std::vector<int> removed;
    long long t = 0;
    for (int s = 0; s < inst.n; ++s) {
        const int j = ord[s];
        accepted.push_back(j);
        t += inst.a[j];
        if (t > inst.d[j]) {
            // drop the accepted job with the largest basic processing time
            int posMax = 0;
            for (int k = 1; k < static_cast<int>(accepted.size()); ++k)
                if (inst.a[accepted[k]] > inst.a[accepted[posMax]]) posMax = k;
            t -= inst.a[accepted[posMax]];
            removed.push_back(accepted[posMax]);
            accepted.erase(accepted.begin() + posMax);
        }
    }

    std::vector<int> sequence = accepted;  // on-time (EDD) first ...
    sequence.insert(sequence.end(), removed.begin(), removed.end());  // ... removed last

    // Honest objective: simulate the produced sequence under the real rule.
    return evaluate(inst, sequence);
}

}  // namespace heuristic

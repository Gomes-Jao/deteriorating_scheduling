#include "generator.hpp"
#include <algorithm>
#include <random>

namespace gen {

Instance random(const Params& p) {
    std::mt19937_64 rng(p.seed);
    std::uniform_int_distribution<long long> da(p.aMin, p.aMax);
    std::uniform_int_distribution<long long> db(p.bMin, p.bMax);
    const long long ddMax = std::max(p.ddMin, p.ddFactor * static_cast<long long>(p.n));
    std::uniform_int_distribution<long long> dd(p.ddMin, ddMax);

    std::vector<long long> a(p.n), b(p.n), d(p.n);
    for (int i = 0; i < p.n; ++i) {
        a[i] = da(rng);
        b[i] = db(rng);
        d[i] = dd(rng);
    }
    return Instance(std::move(a), std::move(b), std::move(d));
}

}  // namespace gen

#include "ga.hpp"
#include "evaluate.hpp"
#include "moore_hodgson.hpp"

#include <algorithm>
#include <numeric>
#include <random>
#include <vector>

namespace ga {

namespace {

using Chromosome = std::vector<int>;

long long fitness(const Instance& inst, const Chromosome& c) {
    return evaluate(inst, c).makespan;  // lower is better
}

// Order crossover (OX): copy a random slice of p1, then fill the remaining
// positions with the genes of p2 in their original order. Always feasible.
Chromosome orderCrossover(const Chromosome& p1, const Chromosome& p2,
                          std::mt19937_64& rng) {
    const int n = static_cast<int>(p1.size());
    if (n <= 2) return p1;
    std::uniform_int_distribution<int> pos(0, n - 1);
    int i = pos(rng), j = pos(rng);
    if (i > j) std::swap(i, j);

    Chromosome child(n, -1);
    std::vector<char> used(n, 0);
    for (int k = i; k <= j; ++k) { child[k] = p1[k]; used[p1[k]] = 1; }

    int write = (j + 1) % n;
    for (int t = 0; t < n; ++t) {
        const int gene = p2[(j + 1 + t) % n];
        if (!used[gene]) {
            child[write] = gene;
            used[gene] = 1;
            write = (write + 1) % n;
        }
    }
    return child;
}

void swapMutation(Chromosome& c, std::mt19937_64& rng) {
    const int n = static_cast<int>(c.size());
    if (n < 2) return;
    std::uniform_int_distribution<int> pos(0, n - 1);
    std::swap(c[pos(rng)], c[pos(rng)]);
}

int tournament(const std::vector<long long>& fit, int k, std::mt19937_64& rng) {
    std::uniform_int_distribution<int> pick(0, static_cast<int>(fit.size()) - 1);
    int best = pick(rng);
    for (int t = 1; t < k; ++t) {
        int cand = pick(rng);
        if (fit[cand] < fit[best]) best = cand;
    }
    return best;
}

}  // namespace

Solution solve(const Instance& inst, const Params& p) {
    const int n = inst.n;
    if (n == 0) { Solution s; s.reconstructed = true; return s; }
    if (n == 1) return evaluate(inst, {0});

    std::mt19937_64 rng(p.seed);

    // ---- initial population --------------------------------------------------
    std::vector<Chromosome> pop;
    pop.reserve(p.popSize);

    Chromosome base(n);
    std::iota(base.begin(), base.end(), 0);

    if (p.seedHeuristic) {
        // EDD order
        Chromosome edd = base;
        std::stable_sort(edd.begin(), edd.end(),
                         [&](int a, int b) { return inst.d[a] < inst.d[b]; });
        pop.push_back(edd);
        // Moore-Hodgson schedule
        pop.push_back(heuristic::mooreHodgson(inst).sequence);
    }
    while (static_cast<int>(pop.size()) < p.popSize) {
        Chromosome c = base;
        std::shuffle(c.begin(), c.end(), rng);
        pop.push_back(std::move(c));
    }

    std::vector<long long> fit(pop.size());
    for (size_t i = 0; i < pop.size(); ++i) fit[i] = fitness(inst, pop[i]);

    int bestIdx = static_cast<int>(std::min_element(fit.begin(), fit.end()) - fit.begin());
    Chromosome best = pop[bestIdx];
    long long bestFit = fit[bestIdx];

    std::uniform_real_distribution<double> prob(0.0, 1.0);

    // ---- evolution -----------------------------------------------------------
    for (int gen = 0; gen < p.generations; ++gen) {
        std::vector<Chromosome> next;
        next.reserve(p.popSize);
        next.push_back(best);  // elitism

        while (static_cast<int>(next.size()) < p.popSize) {
            const int pa = tournament(fit, p.tournamentSize, rng);
            const int pb = tournament(fit, p.tournamentSize, rng);
            Chromosome child = (prob(rng) < p.crossoverProb)
                                   ? orderCrossover(pop[pa], pop[pb], rng)
                                   : pop[pa];
            if (prob(rng) < p.mutationProb) swapMutation(child, rng);
            next.push_back(std::move(child));
        }

        pop.swap(next);
        for (size_t i = 0; i < pop.size(); ++i) {
            fit[i] = fitness(inst, pop[i]);
            if (fit[i] < bestFit) { bestFit = fit[i]; best = pop[i]; }
        }
    }

    return evaluate(inst, best);  // fill makespan / on-time / tardy / sequence
}

}  // namespace ga

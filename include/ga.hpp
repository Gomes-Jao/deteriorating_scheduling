#pragma once
#include "instance.hpp"
#include "solution.hpp"
#include <cstdint>

// Genetic algorithm for 1 | p_j = a_j + u_j b_j , d_j | C_max, modelled after
// the metaheuristic described in the reference paper:
//   * representation : a permutation (chromosome) of job indices;
//   * fitness        : the true makespan of the permutation (lower is better);
//   * crossover      : order crossover (OX), the feasibility-preserving form of
//                      the paper's one-point crossover for permutations;
//   * mutation       : swap of two random positions (2-opt move);
//   * selection      : tournament selection;
//   * elitism        : the best individual is always carried over.
// Default parameters follow Table 6 of the paper.
namespace ga {

struct Params {
    int popSize = 20;
    double crossoverProb = 0.8;
    double mutationProb = 0.2;
    int generations = 100;
    int tournamentSize = 3;
    bool seedHeuristic = true;  // inject EDD + Moore-Hodgson individuals
    uint64_t seed = 12345;
};

Solution solve(const Instance& inst, const Params& p = Params());

}  // namespace ga

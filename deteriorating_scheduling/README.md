# Single-machine scheduling with due-date deterioration — exact DP + heuristics

Solver and experimental toolkit for the single-machine problem

> **1 | p_j = a_j + u_j·b_j , d_j | C_max**

studied by Kerdali & Boudhar (2025). Each job `j` has a basic processing time
`a_j`, a due date `d_j`, and a penalty `b_j` added to its processing time if it
completes after `d_j` (i.e. `u_j = 1` when `s_j + a_j > d_j`). The goal is to
minimize the makespan `C_max`.

## Key idea

Since `C_max = Σ a_j + Σ b_j·u_j` and `Σ a_j` is constant, minimizing the
makespan is **equivalent to minimizing the total weighted number of tardy jobs**
`1 || Σ w_j U_j`, with `p_j = a_j`, `w_j = b_j` and the same due dates. In an
optimal schedule the late jobs go to the end and the on-time jobs are sequenced
in EDD order. This reduction (which the original paper does not exploit) unlocks
a fast **exact pseudo-polynomial dynamic program** instead of the paper's big-M
MILP + metaheuristics.

The DP runs in `O(n · Σ a_j)` time. With bounded processing times (`a_j ≤ 50`)
this is effectively `O(n²)`, so it solves instances with thousands of jobs to
proven optimality in well under a second — far beyond the ~40 jobs the paper's
MILP could handle in one hour.

## Methods implemented

| Method | What it does | Guarantee |
|--------|--------------|-----------|
| **DP** (`dp_solver`) | Exact pseudo-polynomial DP via the `Σ w_j U_j` reduction, with schedule reconstruction | Optimal |
| **Moore-Hodgson** (`moore_hodgson`) | `O(n log n)` greedy; minimizes the *number* of late jobs | Optimal only for equal penalties; heuristic otherwise |
| **MH + Local Search** (`hybrid`) | Moore-Hodgson seed + local search on the on-time/late partition (weight-improving swaps) | Heuristic; never worse than MH |
| **Genetic Algorithm** (`ga`) | The paper's metaheuristic: permutation encoding, order crossover, swap mutation, tournament selection (defaults from Table 6) | Heuristic |

## Build

Requires CMake and a C++17 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure   # optional: 3000-instance correctness test
```

The executable is `build/scheduler` (Linux/macOS), or `build\Release\scheduler.exe`
/ `build\scheduler.exe` on Windows depending on the generator.

> If CMake complains about a stale `CMakeCache.txt` (e.g. a `build/` folder copied
> from another machine), delete the build directory and reconfigure:
> `rm -rf build` (PowerShell: `Remove-Item -Recurse -Force build`).

## Usage

```bash
# Paper's 4-job example (optimal makespan = 13)
./build/scheduler demo

# Generate one random instance to a file
./build/scheduler generate --n 30 --seed 7 --out inst.txt

# Solve one instance with all four methods (DP optimum + MH + hybrid + GA)
./build/scheduler solve inst.txt

# DP vs Moore-Hodgson
./build/scheduler benchmark --sizes 10,100,1000 --reps 20 --csv benchmark_results.csv

# DP vs Genetic Algorithm
./build/scheduler compare --sizes 10,40,100,1000 --reps 20 --csv dp_vs_ga.csv

# Four-way comparison: DP vs MH vs hybrid vs GA (+ optional instance dump)
./build/scheduler compare-all --sizes 10,50,100,500,1000,2000,5000 --reps 100 --seed 1 \
    --csv results_100reps.csv --dump-instances test_instances.txt

# Only generate the test instances (no solving)
./build/scheduler dump --sizes 10,50,100,500,1000,2000,5000 --reps 100 --seed 1 \
    --out test_instances.txt
```

### Full battery in one step

`run_battery.sh` (Linux/macOS) and `run_battery.bat` (Windows) build the project,
dump the exact test instances, and run the four-method comparison with 100
instances per size, producing `results_100reps.csv` and `test_instances.txt`.

```bash
chmod +x run_battery.sh && ./run_battery.sh      # Linux/macOS
```
```bat
run_battery.bat                                  :: Windows
```

### Common options

`--sizes a,b,c` job counts; `--reps R` instances per size; `--seed S` instance
seed; `--ga-seed G` GA seed; `--pop P` / `--gen G` GA population / generations;
`--csv FILE` export table; `--dump-instances FILE` save instances used.

Instances are reproducible: each one is `gen::random(n, seed + 1000·n + r)` for
repetition `r`, so `dump` and `compare-all` with the same `--seed` use identical
data. Generation scheme matches the paper: `a_j, b_j ~ U[1,50]`, `d_j ~ U[25, 15n]`.

## File formats

**Instance file** (`generate` output / `solve` input):

```
n
a_1 b_1 d_1
...
a_n b_n d_n
```

**CSV columns**

* `benchmark`: `n, reps, dp_avg_ms, dp_max_ms, heur_avg_gap_pct, heur_max_gap_pct, heur_optimal_count`
* `compare`: `n, reps, dp_avg_ms, dp_max_ms, ga_avg_ms, ga_max_ms, ga_avg_gap_pct, ga_max_gap_pct, ga_optimal_count`
* `compare-all`: `n, reps, dp_avg_ms, dp_opt, mh_avg_ms, mh_avg_gap_pct, mh_opt, hyb_avg_ms, hyb_avg_gap_pct, hyb_opt, ga_avg_ms, ga_avg_gap_pct, ga_opt`

Gaps are `(method − DP_optimum) / DP_optimum · 100%`. The DP optimum is the exact
reference; its gap is 0 and it is optimal on every instance.

## Project layout

```
include/   instance, solution, evaluate, dp_solver, moore_hodgson, hybrid, ga, generator
src/       implementations + main.cpp (CLI)
tests/     test_correctness.cpp  (brute force vs DP over 3000 random instances)
run_battery.sh / run_battery.bat
CMakeLists.txt
```

## Notes & caveats

* **Pseudo-polynomial:** the DP is fast because processing times are small. If
  `a_j` could be very large, `Σ a_j` (and the DP table) would blow up — the DP is
  polynomial in the *value* of the numbers, not their bit-length.
* **Timing precision:** sub-millisecond averages (a few microseconds) are at the
  noise floor of the clock and should be read as "effectively instantaneous", not
  as exact figures. Trust the millisecond-and-up measurements for comparison.
* **Heuristic quality:** Moore-Hodgson minimizes the *count* of late jobs and
  ignores the penalties `b_j`; the hybrid corrects this with weight-aware swaps.
  Only the DP guarantees optimality.

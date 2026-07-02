#!/usr/bin/env bash
# Final battery: 100 instances per size, four methods (DP, Moore-Hodgson,
# MH+LocalSearch hybrid, GA). Builds the project, dumps the exact test
# instances, then runs the comparison and writes the results table to CSV.
set -e
cd "$(dirname "$0")"

# 1) Build (Release)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

SIZES=10,50,100,500,1000,2000,5000
REPS=100
SEED=1
EXE=./build/scheduler

# 2) Save the exact test instances used (no solving)
"$EXE" dump --sizes "$SIZES" --reps "$REPS" --seed "$SEED" --out test_instances.txt

# 3) Run the four-method battery and export the results table
"$EXE" compare-all --sizes "$SIZES" --reps "$REPS" --seed "$SEED" \
       --csv results_100reps.csv

echo
echo "Done."
echo "  Results table : results_100reps.csv"
echo "  Test data     : test_instances.txt"
echo "Note: n=5000 with 100 reps may take a couple of minutes (DP ~0.4s/instance)."

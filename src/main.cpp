#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "dp_solver.hpp"
#include "ga.hpp"
#include "generator.hpp"
#include "hybrid.hpp"
#include "instance.hpp"
#include "moore_hodgson.hpp"

using clk = std::chrono::high_resolution_clock;

static double ms(clk::time_point a, clk::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}

static std::string argVal(int argc, char** argv, const std::string& key,
                          const std::string& def) {
    for (int i = 2; i < argc - 1; ++i)
        if (key == argv[i]) return argv[i + 1];
    return def;
}

static std::vector<int> parseInts(const std::string& s) {
    std::vector<int> v;
    std::stringstream ss(s);
    std::string tok;
    while (std::getline(ss, tok, ','))
        if (!tok.empty()) v.push_back(std::stoi(tok));
    return v;
}

static void printSolution(const Instance& inst, const Solution& sol,
                          const std::string& label) {
    std::cout << "[" << label << "] makespan = " << sol.makespan
              << "   (sumA = " << inst.sumA()
              << "  +  tardy penalty = " << sol.tardyWeight << ")\n";
    std::cout << "    on-time jobs (" << sol.onTime.size() << "): ";
    for (int j : sol.onTime) std::cout << j << " ";
    std::cout << "\n    tardy jobs   (" << sol.tardy.size() << "): ";
    for (int j : sol.tardy) std::cout << j << " ";
    std::cout << "\n    sequence: ";
    for (int j : sol.sequence) std::cout << j << " ";
    std::cout << "\n";
}

static int doGenerate(int argc, char** argv) {
    gen::Params p;
    p.n = std::stoi(argVal(argc, argv, "--n", "20"));
    p.seed = std::stoull(argVal(argc, argv, "--seed", "12345"));
    const std::string out = argVal(argc, argv, "--out", "");
    const Instance inst = gen::random(p);
    if (out.empty()) {
        std::cout << inst.n << "\n";
        for (int i = 0; i < inst.n; ++i)
            std::cout << inst.a[i] << " " << inst.b[i] << " " << inst.d[i] << "\n";
    } else {
        inst.toFile(out);
        std::cerr << "wrote " << inst.n << "-job instance to " << out << "\n";
    }
    return 0;
}

static int doSolve(int argc, char** argv) {
    if (argc < 3) { std::cerr << "usage: scheduler solve <file>\n"; return 1; }
    const Instance inst = Instance::fromFile(argv[2]);
    auto t0 = clk::now();
    const Solution dpSol = dp::solve(inst, true);
    auto t1 = clk::now();
    const Solution hSol = heuristic::mooreHodgson(inst);
    auto t2 = clk::now();
    const Solution hyb = hybrid::mhLocalSearch(inst);
    auto t3 = clk::now();
    const Solution gaSol = ga::solve(inst);
    auto t4 = clk::now();
    std::cout << "n = " << inst.n << "   sumA = " << inst.sumA()
              << "   sumB = " << inst.sumB() << "\n\n";
    printSolution(inst, dpSol, "DP-OPTIMAL");
    std::cout << "    time: " << std::fixed << std::setprecision(3) << ms(t0, t1) << " ms\n\n";
    printSolution(inst, hSol, "Moore-Hodgson");
    std::cout << "    time: " << ms(t1, t2) << " ms\n\n";
    printSolution(inst, hyb, "MH+LocalSearch");
    std::cout << "    time: " << ms(t2, t3) << " ms\n\n";
    printSolution(inst, gaSol, "Genetic-Algorithm");
    std::cout << "    time: " << ms(t3, t4) << " ms\n";
    auto gap = [&](long long v) {
        return dpSol.makespan > 0 ? 100.0 * (v - dpSol.makespan) / dpSol.makespan : 0.0; };
    std::cout << "\nGap vs optimal:  MH = " << std::setprecision(2) << gap(hSol.makespan)
              << " %   MH+LS = " << gap(hyb.makespan)
              << " %   GA = " << gap(gaSol.makespan) << " %\n";
    return 0;
}

static int doBenchmark(int argc, char** argv) {
    const std::vector<int> sizes = parseInts(argVal(argc, argv, "--sizes", "10,20,50,100,200,500,1000"));
    const int reps = std::stoi(argVal(argc, argv, "--reps", "10"));
    const uint64_t seed = std::stoull(argVal(argc, argv, "--seed", "1"));
    const std::string csvPath = argVal(argc, argv, "--csv", "");
    std::ofstream csv;
    if (!csvPath.empty()) {
        csv.open(csvPath);
        if (!csv) throw std::runtime_error("cannot write CSV file: " + csvPath);
        csv << "n,reps,dp_avg_ms,dp_max_ms,heur_avg_gap_pct,heur_max_gap_pct,heur_optimal_count\n";
    }
    std::cout << std::left << std::setw(8) << "n" << std::setw(14) << "DP avg(ms)"
              << std::setw(14) << "DP max(ms)" << std::setw(13) << "H avg gap%"
              << std::setw(13) << "H max gap%" << "heur optimal\n";
    std::cout << std::string(72, '-') << "\n";
    for (int n : sizes) {
        double tSum = 0, tMax = 0, gSum = 0, gMax = 0; int opt = 0;
        for (int r = 0; r < reps; ++r) {
            gen::Params p; p.n = n; p.seed = seed + 1000ull * (uint64_t)n + r;
            const Instance inst = gen::random(p);
            auto t0 = clk::now();
            const Solution dpSol = dp::solve(inst, false);
            auto t1 = clk::now();
            const Solution hSol = heuristic::mooreHodgson(inst);
            const double tt = ms(t0, t1); tSum += tt; tMax = std::max(tMax, tt);
            const double g = dpSol.makespan > 0 ? 100.0 * (hSol.makespan - dpSol.makespan) / dpSol.makespan : 0.0;
            gSum += g; gMax = std::max(gMax, g);
            if (hSol.makespan == dpSol.makespan) ++opt;
        }
        std::cout << std::left << std::setw(8) << n << std::fixed << std::setprecision(3)
                  << std::setw(14) << (tSum / reps) << std::setw(14) << tMax
                  << std::setw(13) << (gSum / reps) << std::setw(13) << gMax
                  << (std::to_string(opt) + "/" + std::to_string(reps)) << "\n";
        if (csv) csv << n << "," << reps << "," << std::fixed << std::setprecision(3)
                     << (tSum / reps) << "," << tMax << "," << (gSum / reps) << "," << gMax << "," << opt << "\n";
    }
    if (csv) std::cerr << "wrote benchmark results to " << csvPath << "\n";
    return 0;
}

static int doCompare(int argc, char** argv) {
    const std::vector<int> sizes = parseInts(argVal(argc, argv, "--sizes", "10,20,40,100,500,1000"));
    const int reps = std::stoi(argVal(argc, argv, "--reps", "20"));
    const uint64_t seed = std::stoull(argVal(argc, argv, "--seed", "1"));
    const uint64_t gaSeed = std::stoull(argVal(argc, argv, "--ga-seed", "777"));
    const std::string csvPath = argVal(argc, argv, "--csv", "");
    ga::Params gp;
    gp.popSize = std::stoi(argVal(argc, argv, "--pop", "20"));
    gp.generations = std::stoi(argVal(argc, argv, "--gen", "100"));
    std::ofstream csv;
    if (!csvPath.empty()) {
        csv.open(csvPath);
        if (!csv) throw std::runtime_error("cannot write CSV file: " + csvPath);
        csv << "n,reps,dp_avg_ms,dp_max_ms,ga_avg_ms,ga_max_ms,ga_avg_gap_pct,ga_max_gap_pct,ga_optimal_count\n";
    }
    std::cout << "GA parameters: pop=" << gp.popSize << " gen=" << gp.generations
              << " pc=" << gp.crossoverProb << " pm=" << gp.mutationProb << "\n\n";
    std::cout << std::left << std::setw(7) << "n" << std::setw(12) << "DP avg(ms)"
              << std::setw(12) << "GA avg(ms)" << std::setw(13) << "GA avg gap%"
              << std::setw(13) << "GA max gap%" << "GA reaches opt\n";
    std::cout << std::string(72, '-') << "\n";
    for (int n : sizes) {
        double dpSum = 0, dpMax = 0, gaSum = 0, gaMax = 0, gSum = 0, gMax = 0; int opt = 0;
        for (int r = 0; r < reps; ++r) {
            gen::Params p; p.n = n; p.seed = seed + 1000ull * (uint64_t)n + r;
            const Instance inst = gen::random(p);
            auto t0 = clk::now();
            const Solution dpSol = dp::solve(inst, false);
            auto t1 = clk::now();
            gp.seed = gaSeed + 1000ull * (uint64_t)n + r;
            auto t2 = clk::now();
            const Solution gaSol = ga::solve(inst, gp);
            auto t3 = clk::now();
            const double dpT = ms(t0, t1), gaT = ms(t2, t3);
            dpSum += dpT; dpMax = std::max(dpMax, dpT);
            gaSum += gaT; gaMax = std::max(gaMax, gaT);
            const double g = dpSol.makespan > 0 ? 100.0 * (gaSol.makespan - dpSol.makespan) / dpSol.makespan : 0.0;
            gSum += g; gMax = std::max(gMax, g);
            if (gaSol.makespan == dpSol.makespan) ++opt;
        }
        std::cout << std::left << std::setw(7) << n << std::fixed << std::setprecision(3)
                  << std::setw(12) << (dpSum / reps) << std::setw(12) << (gaSum / reps)
                  << std::setw(13) << (gSum / reps) << std::setw(13) << gMax
                  << (std::to_string(opt) + "/" + std::to_string(reps)) << "\n";
        if (csv) csv << n << "," << reps << "," << std::fixed << std::setprecision(3)
                     << (dpSum / reps) << "," << dpMax << "," << (gaSum / reps) << "," << gaMax << ","
                     << (gSum / reps) << "," << gMax << "," << opt << "\n";
    }
    if (csv) std::cerr << "wrote comparison results to " << csvPath << "\n";
    return 0;
}

// Four-way comparison: DP (exact) vs Moore-Hodgson vs MH+LocalSearch vs GA.
static int doCompareAll(int argc, char** argv) {
    const std::vector<int> sizes = parseInts(argVal(argc, argv, "--sizes", "10,20,40,100,500,1000"));
    const int reps = std::stoi(argVal(argc, argv, "--reps", "20"));
    const uint64_t seed = std::stoull(argVal(argc, argv, "--seed", "1"));
    const uint64_t gaSeed = std::stoull(argVal(argc, argv, "--ga-seed", "777"));
    const std::string csvPath = argVal(argc, argv, "--csv", "");
    const std::string dumpPath = argVal(argc, argv, "--dump-instances", "");
    ga::Params gp;
    gp.popSize = std::stoi(argVal(argc, argv, "--pop", "20"));
    gp.generations = std::stoi(argVal(argc, argv, "--gen", "100"));

    std::ofstream csv;
    if (!csvPath.empty()) {
        csv.open(csvPath);
        if (!csv) throw std::runtime_error("cannot write CSV file: " + csvPath);
        csv << "n,reps,"
               "dp_avg_ms,dp_opt,"
               "mh_avg_ms,mh_avg_gap_pct,mh_opt,"
               "hyb_avg_ms,hyb_avg_gap_pct,hyb_opt,"
               "ga_avg_ms,ga_avg_gap_pct,ga_opt\n";
    }
    std::ofstream dump;
    if (!dumpPath.empty()) {
        dump.open(dumpPath);
        if (!dump) throw std::runtime_error("cannot write dump file: " + dumpPath);
        dump << "# Benchmark instances for compare-all\n"
             << "# format per instance: '# n=<n> seed=<seed>' then n lines 'a b d'\n";
    }

    std::cout << "GA: pop=" << gp.popSize << " gen=" << gp.generations
              << "   (gaps are vs the exact DP optimum)\n\n";
    std::cout << std::left << std::setw(7) << "n"
              << std::setw(11) << "DP ms"
              << std::setw(10) << "MH gap%" << std::setw(10) << "MH ms"
              << std::setw(11) << "Hyb gap%" << std::setw(10) << "Hyb ms"
              << std::setw(10) << "GA gap%" << std::setw(10) << "GA ms" << "\n";
    std::cout << std::string(80, '-') << "\n";

    for (int n : sizes) {
        double dpT = 0, mhT = 0, hyT = 0, gaT = 0;
        double mhG = 0, hyG = 0, gaG = 0;
        int dpOpt = 0, mhOpt = 0, hyOpt = 0, gaOpt = 0;
        for (int r = 0; r < reps; ++r) {
            gen::Params p; p.n = n; p.seed = seed + 1000ull * (uint64_t)n + r;
            const Instance inst = gen::random(p);
            if (dump) {
                dump << "# n=" << n << " seed=" << p.seed << "\n" << n << "\n";
                for (int i = 0; i < n; ++i)
                    dump << inst.a[i] << " " << inst.b[i] << " " << inst.d[i] << "\n";
            }

            auto a0 = clk::now();
            const Solution dpSol = dp::solve(inst, false);
            auto a1 = clk::now();
            const Solution mh = heuristic::mooreHodgson(inst);
            auto a2 = clk::now();
            const Solution hy = hybrid::mhLocalSearch(inst);
            auto a3 = clk::now();
            gp.seed = gaSeed + 1000ull * (uint64_t)n + r;
            const Solution ga_ = ga::solve(inst, gp);
            auto a4 = clk::now();

            dpT += ms(a0, a1); mhT += ms(a1, a2); hyT += ms(a2, a3); gaT += ms(a3, a4);
            auto gap = [&](long long v) {
                return dpSol.makespan > 0 ? 100.0 * (v - dpSol.makespan) / dpSol.makespan : 0.0; };
            mhG += gap(mh.makespan); hyG += gap(hy.makespan); gaG += gap(ga_.makespan);
            ++dpOpt;  // DP is always optimal by construction
            if (mh.makespan == dpSol.makespan) ++mhOpt;
            if (hy.makespan == dpSol.makespan) ++hyOpt;
            if (ga_.makespan == dpSol.makespan) ++gaOpt;
        }
        std::cout << std::left << std::setw(7) << n << std::fixed << std::setprecision(3)
                  << std::setw(11) << (dpT / reps)
                  << std::setprecision(2) << std::setw(10) << (mhG / reps)
                  << std::setprecision(3) << std::setw(10) << (mhT / reps)
                  << std::setprecision(2) << std::setw(11) << (hyG / reps)
                  << std::setprecision(3) << std::setw(10) << (hyT / reps)
                  << std::setprecision(2) << std::setw(10) << (gaG / reps)
                  << std::setprecision(3) << std::setw(10) << (gaT / reps) << "\n";
        if (csv) csv << n << "," << reps << "," << std::fixed << std::setprecision(3)
                     << (dpT / reps) << "," << dpOpt << ","
                     << (mhT / reps) << "," << std::setprecision(2) << (mhG / reps) << "," << mhOpt << ","
                     << std::setprecision(3) << (hyT / reps) << "," << std::setprecision(2) << (hyG / reps) << "," << hyOpt << ","
                     << std::setprecision(3) << (gaT / reps) << "," << std::setprecision(2) << (gaG / reps) << "," << gaOpt << "\n";
    }
    if (csv) std::cerr << "wrote comparison to " << csvPath << "\n";
    if (dump) std::cerr << "wrote instances to " << dumpPath << "\n";
    return 0;
}

// Generate ONLY the test-battery instances (no solving) so the exact data set
// can be saved/inspected. The seed formula matches compare-all, so the dumped
// instances are bit-for-bit the ones compare-all will evaluate with the same
// --seed.
static int doDump(int argc, char** argv) {
    const std::vector<int> sizes = parseInts(argVal(argc, argv, "--sizes", "10,50,100,500,1000,2000,5000"));
    const int reps = std::stoi(argVal(argc, argv, "--reps", "100"));
    const uint64_t seed = std::stoull(argVal(argc, argv, "--seed", "1"));
    const std::string out = argVal(argc, argv, "--out", "test_instances.txt");
    std::ofstream f(out);
    if (!f) throw std::runtime_error("cannot write file: " + out);
    f << "# Test-battery instances (a_j b_j d_j per line)\n"
      << "# per instance: '# n=<n> seed=<seed>' then n lines 'a b d'\n";
    long long count = 0;
    for (int n : sizes)
        for (int r = 0; r < reps; ++r) {
            gen::Params p; p.n = n; p.seed = seed + 1000ull * (uint64_t)n + r;
            const Instance inst = gen::random(p);
            f << "# n=" << n << " seed=" << p.seed << "\n" << n << "\n";
            for (int i = 0; i < n; ++i)
                f << inst.a[i] << " " << inst.b[i] << " " << inst.d[i] << "\n";
            ++count;
        }
    std::cerr << "wrote " << count << " instances to " << out << "\n";
    return 0;
}

static int doDemo() {
    const Instance inst({2, 4, 1, 3}, {3, 1, 4, 2}, {5, 5, 5, 5});
    std::cout << "Paper's 4-job instance (common due date d = 5).\nExpected optimal makespan = 13.\n\n";
    const Solution dpSol = dp::solve(inst, true);
    printSolution(inst, dpSol, "DP-OPTIMAL");
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: scheduler <mode> [options]\n"
                  << "  modes: demo | generate | solve | benchmark | compare | compare-all | dump\n"
                  << "  compare-all [--sizes a,b,c] [--reps R] [--seed S] [--ga-seed G]\n"
                  << "              [--pop P] [--gen G] [--csv FILE] [--dump-instances FILE]\n"
                  << "  dump        [--sizes a,b,c] [--reps R] [--seed S] [--out FILE]\n";
        return 1;
    }
    const std::string mode = argv[1];
    try {
        if (mode == "demo")        return doDemo();
        if (mode == "generate")    return doGenerate(argc, argv);
        if (mode == "solve")       return doSolve(argc, argv);
        if (mode == "benchmark")   return doBenchmark(argc, argv);
        if (mode == "compare")     return doCompare(argc, argv);
        if (mode == "compare-all") return doCompareAll(argc, argv);
        if (mode == "dump")        return doDump(argc, argv);
        std::cerr << "unknown mode: " << mode << "\n"; return 1;
    } catch (const std::exception& e) { std::cerr << "error: " << e.what() << "\n"; return 1; }
}

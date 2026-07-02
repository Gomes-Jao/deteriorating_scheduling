#pragma once
#include <string>
#include <vector>

// An instance of the single-machine deteriorating-jobs problem
//   1 | p_j = a_j + u_j b_j , d_j | C_max
// Each job j has:
//   a_j : basic processing time
//   b_j : deterioration penalty paid if the job completes after its due date
//   d_j : due date
// u_j = 1 iff the job's basic completion time (start + a_j) exceeds d_j.
struct Instance {
    int n = 0;
    std::vector<long long> a;  // basic processing times
    std::vector<long long> b;  // deterioration penalties
    std::vector<long long> d;  // due dates

    Instance() = default;
    Instance(std::vector<long long> a_,
             std::vector<long long> b_,
             std::vector<long long> d_);

    long long sumA() const;  // sum of basic processing times (a constant lower bound)
    long long sumB() const;  // sum of all penalties (relates to the upper bound)

    static Instance fromFile(const std::string& path);
    void toFile(const std::string& path) const;
};

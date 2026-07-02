#include "instance.hpp"
#include <fstream>
#include <stdexcept>

Instance::Instance(std::vector<long long> a_,
                   std::vector<long long> b_,
                   std::vector<long long> d_)
    : n(static_cast<int>(a_.size())),
      a(std::move(a_)), b(std::move(b_)), d(std::move(d_)) {
    if (a.size() != b.size() || a.size() != d.size())
        throw std::invalid_argument("a, b and d must have the same length");
}

long long Instance::sumA() const {
    long long s = 0;
    for (long long x : a) s += x;
    return s;
}

long long Instance::sumB() const {
    long long s = 0;
    for (long long x : b) s += x;
    return s;
}

Instance Instance::fromFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open file: " + path);
    int n;
    if (!(in >> n) || n < 0) throw std::runtime_error("bad header in file: " + path);
    std::vector<long long> a(n), b(n), d(n);
    for (int i = 0; i < n; ++i)
        if (!(in >> a[i] >> b[i] >> d[i]))
            throw std::runtime_error("bad data in file: " + path);
    return Instance(std::move(a), std::move(b), std::move(d));
}

void Instance::toFile(const std::string& path) const {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write file: " + path);
    out << n << "\n";
    for (int i = 0; i < n; ++i)
        out << a[i] << " " << b[i] << " " << d[i] << "\n";
}

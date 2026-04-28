#pragma once

#include "Math.h"

#include <cstdint>
#include <random>
#include <vector>

namespace rt {

class Rng {
public:
    explicit Rng(uint64_t seed = 0x9E3779B97F4A7C15ull) : eng_(seed) {}

    void seed(uint64_t s) { eng_.seed(s); }

    double uniform() {
        std::uniform_real_distribution<double> d(0.0, 1.0);
        return d(eng_);
    }

    double uniform(double lo, double hi) {
        std::uniform_real_distribution<double> d(lo, hi);
        return d(eng_);
    }

private:
    std::mt19937_64 eng_;
};

inline void stratifiedUnitSquare(int N, Rng& rng, std::vector<glm::dvec2>& out) {
    out.clear();
    out.reserve(static_cast<size_t>(N) * N);
    double inv = 1.0 / double(N);
    for (int j = 0; j < N; ++j) {
        for (int i = 0; i < N; ++i) {
            double u = (double(i) + rng.uniform()) * inv;
            double v = (double(j) + rng.uniform()) * inv;
            out.emplace_back(u, v);
        }
    }
}

inline int stratifiedGridFromCount(int n) {
    if (n < 1) n = 1;
    int N = static_cast<int>(std::floor(std::sqrt(double(n))));
    if (N < 1) N = 1;
    return N;
}

}

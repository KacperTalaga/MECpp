#include "eurosim/core/rng.hpp"

#include <cassert>
#include <cmath>
#include <numbers>

namespace eurosim::core {

namespace {

inline constexpr int kMantissaShift = 11;           // 64 - 53 bits of a double mantissa
inline constexpr double kTwoToMinus53 = 0x1.0p-53;  // 1 / 2^53
inline constexpr double kMaxPoissonLambda = 30.0;   // exp(-lambda) still far from underflow

// SplitMix64 constants (Steele, Lea, Flood: "Fast splittable pseudorandom number generators").
inline constexpr std::uint64_t kSplitMixIncrement = 0x9E3779B97F4A7C15ULL;
inline constexpr std::uint64_t kSplitMixMul1 = 0xBF58476D1CE4E5B9ULL;
inline constexpr std::uint64_t kSplitMixMul2 = 0x94D049BB133111EBULL;
inline constexpr int kSplitMixShift1 = 30;
inline constexpr int kSplitMixShift2 = 27;
inline constexpr int kSplitMixShift3 = 31;

}  // namespace

Rng::Rng(std::uint64_t seed) : engine_(seed) {}

std::uint64_t Rng::nextU64() {
    return engine_();
}

double Rng::uniform01() {
    return static_cast<double>(nextU64() >> kMantissaShift) * kTwoToMinus53;
}

bool Rng::bernoulli(double p) {
    return uniform01() < p;
}

int Rng::poisson(double lambda) {
    assert(lambda >= 0.0 && lambda <= kMaxPoissonLambda);
    if (lambda == 0.0) {
        return 0;
    }
    const double limit = std::exp(-lambda);
    int k = 0;
    double product = 1.0;
    do {
        ++k;
        product *= uniform01();
    } while (product > limit);
    return k - 1;
}

double Rng::normal(double mean, double sd) {
    if (sd == 0.0) {
        return mean;
    }
    // u1 in (0, 1] keeps log(u1) finite.
    const double u1 = 1.0 - uniform01();
    const double u2 = uniform01();
    return mean + sd * std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * std::numbers::pi * u2);
}

std::uint64_t splitMix64(std::uint64_t x) {
    std::uint64_t z = x + kSplitMixIncrement;
    z = (z ^ (z >> kSplitMixShift1)) * kSplitMixMul1;
    z = (z ^ (z >> kSplitMixShift2)) * kSplitMixMul2;
    return z ^ (z >> kSplitMixShift3);
}

std::uint64_t chunkSeed(std::uint64_t seed, std::uint64_t chunkIndex) {
    return splitMix64(seed ^ splitMix64(chunkIndex));
}

}  // namespace eurosim::core

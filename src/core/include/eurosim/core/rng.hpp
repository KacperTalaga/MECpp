#pragma once

#include <cstdint>
#include <random>

namespace eurosim::core {

/// Deterministic random number generator: the only source of randomness in EuroSim.
/// Uses std::mt19937_64 (its algorithm is fixed by the standard) and implements its own
/// distributions, because <random> distributions differ between MSVC, GCC and Clang.
/// Not thread-safe: each simulating thread owns its Rng and passes it by reference.
class Rng {
public:
    explicit Rng(std::uint64_t seed);

    /// Next raw 64-bit value of the engine.
    [[nodiscard]] std::uint64_t nextU64();

    /// Uniform double in [0, 1) with 53 bits of precision.
    [[nodiscard]] double uniform01();

    /// True with probability p (p <= 0 never, p >= 1 always).
    [[nodiscard]] bool bernoulli(double p);

    /// Poisson-distributed count with mean lambda (Knuth's algorithm).
    /// Precondition (assert): 0 <= lambda <= 30. Returns 0 for lambda == 0.
    [[nodiscard]] int poisson(double lambda);

    /// Normally distributed value (Box–Muller, the second value is not cached).
    /// Returns mean exactly when sd == 0, without consuming randomness.
    [[nodiscard]] double normal(double mean, double sd);

private:
    std::mt19937_64 engine_;
};

/// One SplitMix64 mixing step; used to derive well-spread seeds.
[[nodiscard]] std::uint64_t splitMix64(std::uint64_t x);

/// Seed of simulation chunk chunkIndex for a run with master seed seed.
/// Depends only on (seed, chunkIndex), so results do not depend on the thread count.
[[nodiscard]] std::uint64_t chunkSeed(std::uint64_t seed, std::uint64_t chunkIndex);

}  // namespace eurosim::core

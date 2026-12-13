#pragma once

#include "eurosim/core/interfaces.hpp"
#include "eurosim/montecarlo/stats.hpp"

#include <cstdint>

namespace eurosim::montecarlo {

/// Settings of a Monte Carlo run.
struct RunnerOptions {
    std::int64_t runs = 100000;     ///< number of simulated tournaments, >= 1
    int threads = 0;                ///< worker threads; 0 = std::thread::hardware_concurrency()
    std::uint64_t seed = 0;         ///< master seed; chunk i uses core::chunkSeed(seed, i)
    std::int64_t chunkSize = 1000;  ///< tournaments per chunk, >= 1
};

/// Runs a tournament many times on several threads and aggregates the outcomes.
/// The work is split into fixed-size chunks and each chunk owns its seed, so the
/// resulting Stats are identical for any number of threads (NFR-01).
class Runner {
public:
    /// tournament must outlive the Runner; it is shared by all worker threads.
    Runner(const core::ITournament& tournament, RunnerOptions options);

    /// Calls tournament.validate(fixed) once, then runs options.runs tournaments.
    /// Rethrows the first exception thrown by any worker after all workers stopped.
    /// @throws core::InputError from validate() when the fixed results are inconsistent
    [[nodiscard]] Stats run(const core::FixedResults& fixed) const;

    /// Options this runner was created with.
    [[nodiscard]] const RunnerOptions& options() const { return options_; }

private:
    const core::ITournament& tournament_;
    RunnerOptions options_;
};

}  // namespace eurosim::montecarlo

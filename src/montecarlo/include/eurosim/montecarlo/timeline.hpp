#pragma once

#include "eurosim/core/interfaces.hpp"
#include "eurosim/montecarlo/runner.hpp"
#include "eurosim/montecarlo/stats.hpp"

#include <string>
#include <vector>

namespace eurosim::montecarlo {

/// A point of the odds timeline: simulate with matches 1..lastMatchNumber fixed.
struct Checkpoint {
    std::string label;        ///< e.g. "start", "MD1", "R16"
    int lastMatchNumber = 0;  ///< 0 = nothing fixed (before the tournament)
};

/// Cutoffs from core::kTimelineCutoffs whose matches 1..lastMatchNumber are ALL present
/// in all, in chronological order; stops at the first incomplete cutoff. Always contains "start".
[[nodiscard]] std::vector<Checkpoint> timelineCheckpoints(const core::FixedResults& all);

/// Fixed results with matchNumber <= lastMatchNumber.
[[nodiscard]] core::FixedResults resultsUpTo(const core::FixedResults& all, int lastMatchNumber);

/// Simulation result at one checkpoint.
struct TimelinePoint {
    Checkpoint checkpoint;
    Stats stats;
};

/// One Runner::run per checkpoint, each with the same RunnerOptions (same seed).
/// @throws core::InputError if the fixed results are inconsistent
[[nodiscard]] std::vector<TimelinePoint> runTimeline(const Runner& runner,
                                                     const core::FixedResults& all);

}  // namespace eurosim::montecarlo

#include "eurosim/montecarlo/timeline.hpp"

#include "eurosim/core/match.hpp"

#include <utility>

namespace eurosim::montecarlo {

namespace {

[[nodiscard]] bool allPresentUpTo(const core::FixedResults& all, int lastMatchNumber) {
    for (int n = 1; n <= lastMatchNumber; ++n) {
        if (!all.byMatchNumber.contains(n)) {
            return false;
        }
    }
    return true;
}

}  // namespace

std::vector<Checkpoint> timelineCheckpoints(const core::FixedResults& all) {
    std::vector<Checkpoint> checkpoints;
    for (const auto& cutoff : core::kTimelineCutoffs) {
        if (!allPresentUpTo(all, cutoff.lastMatchNumber)) {
            break;
        }
        checkpoints.push_back(
            {.label = std::string(cutoff.label), .lastMatchNumber = cutoff.lastMatchNumber});
    }
    return checkpoints;
}

core::FixedResults resultsUpTo(const core::FixedResults& all, int lastMatchNumber) {
    core::FixedResults result;
    for (const auto& [matchNumber, match] : all.byMatchNumber) {
        if (matchNumber > lastMatchNumber) {
            break;  // std::map is ordered by match number
        }
        result.byMatchNumber.emplace(matchNumber, match);
    }
    return result;
}

std::vector<TimelinePoint> runTimeline(const Runner& runner, const core::FixedResults& all) {
    std::vector<TimelinePoint> points;
    for (auto& checkpoint : timelineCheckpoints(all)) {
        Stats stats = runner.run(resultsUpTo(all, checkpoint.lastMatchNumber));
        points.push_back({.checkpoint = std::move(checkpoint), .stats = std::move(stats)});
    }
    return points;
}

}  // namespace eurosim::montecarlo

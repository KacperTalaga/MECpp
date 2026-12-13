#pragma once

#include "eurosim/core/interfaces.hpp"
#include "eurosim/core/types.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>

namespace eurosim::montecarlo {

/// Estimated probability with its 95% confidence interval, all in [0, 1].
struct Estimate {
    double p = 0.0;
    double ciLow = 0.0;
    double ciHigh = 0.0;
};

/// Proportion count / runs with the normal-approximation 95% interval
/// p ± 1.96 · sqrt(p(1 − p) / runs), clipped to [0, 1]. Precondition (assert): runs > 0.
[[nodiscard]] Estimate estimate(std::int64_t count, std::int64_t runs);

/// Counters aggregated over many simulated tournaments.
/// Merging is commutative and associative, so the order of merging chunks does not matter.
class Stats {
public:
    /// Key of a final: unordered pair stored as (smaller id, larger id).
    using FinalPair = std::pair<core::TeamId, core::TeamId>;

    /// Adds one tournament outcome.
    void record(const core::TournamentOutcome& outcome);

    /// Adds all counters of other.
    void merge(const Stats& other);

    /// Number of recorded tournaments.
    [[nodiscard]] std::int64_t runs() const { return runs_; }

    /// How many times team reached AT LEAST stage; for Stage::Group this equals runs().
    [[nodiscard]] std::int64_t reachedCount(core::TeamId team, core::Stage stage) const;

    /// How many times team won the tournament.
    [[nodiscard]] std::int64_t championCount(core::TeamId team) const;

    /// How many times team finished its group in place (1–4).
    [[nodiscard]] std::int64_t groupPositionCount(core::TeamId team, int place) const;

    /// How many times team advanced as one of the best third-placed teams.
    [[nodiscard]] std::int64_t advancedAsThirdCount(core::TeamId team) const;

    /// Number of occurrences of every final pairing, keyed by (min id, max id).
    [[nodiscard]] const std::map<FinalPair, std::int64_t>& finals() const { return finals_; }

    /// How many times team met opponent in the round of 16 (symmetric).
    [[nodiscard]] std::int64_t roundOf16OpponentCount(core::TeamId team,
                                                      core::TeamId opponent) const;

    bool operator==(const Stats&) const = default;

private:
    static constexpr std::size_t kStageCount = static_cast<std::size_t>(core::Stage::Final) + 1;
    static constexpr std::size_t kTeams = core::kTeamCount;
    static constexpr std::size_t kPlaces = core::kTeamsPerGroup;

    std::int64_t runs_ = 0;
    std::array<std::array<std::int64_t, kStageCount>, kTeams> reached_{};
    std::array<std::int64_t, kTeams> champion_{};
    std::array<std::array<std::int64_t, kPlaces>, kTeams> groupPosition_{};
    std::array<std::int64_t, kTeams> advancedAsThird_{};
    std::array<std::array<std::int64_t, kTeams>, kTeams> roundOf16Opponent_{};
    std::map<FinalPair, std::int64_t> finals_;
};

}  // namespace eurosim::montecarlo

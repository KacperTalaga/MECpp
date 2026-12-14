#pragma once

#include "eurosim/core/match.hpp"
#include "eurosim/core/team.hpp"
#include "eurosim/core/types.hpp"

#include <array>
#include <span>

namespace eurosim::tournament {

/// One row of a group table (overall or restricted to a subset of teams).
struct StandingRow {
    core::TeamId team = 0;
    int played = 0;
    int wins = 0;
    int draws = 0;
    int losses = 0;
    int goalsFor = 0;
    int goalsAgainst = 0;

    /// 3 points for a win, 1 for a draw.
    [[nodiscard]] int points() const;
    /// goalsFor - goalsAgainst.
    [[nodiscard]] int goalDiff() const;
};

/// Row of `team` counting only matches whose BOTH teams are in `among`
/// (pass all 4 group teams for the overall row). Goals include extra time; penalties are ignored.
[[nodiscard]] StandingRow computeRow(core::TeamId team, std::span<const core::MatchResult> matches,
                                     std::span<const core::TeamId> among);

/// Final order of a group, best first, following UEFA EURO 2024 regulations art. 18 with the
/// project's simplifications: (g) shoot-out and (h) fair play are skipped, and (i) uses the
/// higher pre-tournament Elo, then the team code alphabetically. Deterministic, no randomness.
/// @param groupTeams   the 4 teams of the group (any order)
/// @param groupMatches the 6 matches of the group
/// @param teams        all teams, indexed by TeamId (for Elo and code)
[[nodiscard]] std::array<core::TeamId, 4> rankGroup(const std::array<core::TeamId, 4>& groupTeams,
                                                    std::span<const core::MatchResult> groupMatches,
                                                    std::span<const core::Team> teams);

}  // namespace eurosim::tournament

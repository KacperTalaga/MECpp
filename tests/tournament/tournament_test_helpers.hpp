#pragma once

#include "eurosim/core/match.hpp"
#include "eurosim/core/types.hpp"
#include "eurosim/tournament/euro24_format.hpp"

#include <array>
#include <cstddef>
#include <utility>
#include <vector>

namespace eurosim::tournament_test {

// TeamIds of makeTestTeams() (UEFA EURO 2024 draw order).
inline constexpr core::TeamId GER = 0, SCO = 1, HUN = 2, SUI = 3;
inline constexpr core::TeamId ESP = 4, CRO = 5, ITA = 6, ALB = 7;
inline constexpr core::TeamId SVN = 8, DEN = 9, SRB = 10, ENG = 11;
inline constexpr core::TeamId POL = 12, NED = 13, AUT = 14, FRA = 15;
inline constexpr core::TeamId BEL = 16, SVK = 17, ROU = 18, UKR = 19;
inline constexpr core::TeamId TUR = 20, GEO = 21, POR = 22, CZE = 23;

/// TeamId of draw position `position` (1–4) in group `group` (0–5).
[[nodiscard]] inline core::TeamId teamAt(int group, int position) {
    return static_cast<core::TeamId>(group * core::kTeamsPerGroup + position - 1);
}

/// The 4 teams of a group in draw order.
[[nodiscard]] inline std::array<core::TeamId, 4> groupTeams(int group) {
    return {teamAt(group, 1), teamAt(group, 2), teamAt(group, 3), teamAt(group, 4)};
}

/// The 6 matches of `group` with `scores` given in kGroupFixtures order (orientation of
/// the official schedule).
[[nodiscard]] inline std::vector<core::MatchResult>
groupMatches(int group, const std::array<std::pair<int, int>, 6>& scores) {
    std::vector<core::MatchResult> matches;
    std::size_t i = 0;
    for (const auto& f : tournament::kGroupFixtures) {
        if (f.group != group) {
            continue;
        }
        matches.push_back(core::MatchResult{.matchNumber = f.matchNumber,
                                            .stage = core::Stage::Group,
                                            .teamA = teamAt(group, f.positionA),
                                            .teamB = teamAt(group, f.positionB),
                                            .goalsA = scores[i].first,
                                            .goalsB = scores[i].second});
        ++i;
    }
    return matches;
}

}  // namespace eurosim::tournament_test

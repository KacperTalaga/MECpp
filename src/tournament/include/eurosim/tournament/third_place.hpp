#pragma once

#include "eurosim/core/team.hpp"
#include "eurosim/core/types.hpp"
#include "eurosim/tournament/euro24_format.hpp"
#include "eurosim/tournament/standings.hpp"

#include <array>
#include <span>
#include <string>
#include <string_view>

namespace eurosim::tournament {

/// Ranks the six third-placed teams (UEFA EURO 2024 regulations art. 18.03): points, goal
/// difference, goals scored, wins; fair play is skipped and replaced by the higher
/// pre-tournament Elo, then the team code. Deterministic.
/// @param thirdRows thirdRows[g] = overall row of the team placed 3rd in group g
/// @param teams     all teams, indexed by TeamId
/// @return the best 4, best first
[[nodiscard]] std::array<core::TeamId, 4> rankThirds(const std::array<StandingRow, 6>& thirdRows,
                                                     std::span<const core::Team> teams);

/// Sorted group letters of the qualified thirds, e.g. "CDEF".
[[nodiscard]] std::string thirdPlaceKey(const std::array<core::TeamId, 4>& qualified,
                                        std::span<const core::Team> teams);

/// Allocation of third-placed teams for a key from thirdPlaceKey().
/// Precondition (assert): the key is one of the 15 combinations.
[[nodiscard]] const ThirdPlaceAllocation& allocationFor(std::string_view key);

}  // namespace eurosim::tournament

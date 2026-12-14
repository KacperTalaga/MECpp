#pragma once

#include "eurosim/core/team.hpp"
#include "eurosim/core/types.hpp"
#include "eurosim/tournament/euro24_format.hpp"

#include <array>
#include <map>
#include <span>

namespace eurosim::tournament {

/// A knockout match with both teams known.
struct Fixture {
    int matchNumber;
    core::Stage stage;
    core::TeamId teamA;
    core::TeamId teamB;
};

/// Round-of-16 fixtures (matches 37–44, in kRoundOf16 order) from the final group tables.
/// @param standings       standings[g][place - 1]
/// @param qualifiedThirds the 4 qualified third-placed teams, as returned by rankThirds
/// @param teams           all teams, indexed by TeamId
[[nodiscard]] std::array<Fixture, 8>
roundOf16Fixtures(const std::array<std::array<core::TeamId, 4>, 6>& standings,
                  const std::array<core::TeamId, 4>& qualifiedThirds,
                  std::span<const core::Team> teams);

/// Fixture of a quarter-final, semi-final or the final: teamA = winner of feeder.winnerOfA,
/// teamB = winner of feeder.winnerOfB; stage from core::stageOfMatch.
/// Precondition (assert): winnersByMatch contains both feeder matches.
[[nodiscard]] Fixture feederFixture(const FeederMatch& feeder,
                                    const std::map<int, core::TeamId>& winnersByMatch);

}  // namespace eurosim::tournament

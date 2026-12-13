#pragma once

#include "eurosim/core/team.hpp"

#include <vector>

namespace eurosim::testing {

/// 24 teams of UEFA EURO 2024 in draw order (A1 GER … F4 CZE), id = group * 4 + position - 1,
/// elo = 2000 - 10 * id (distinct, descending), GER is host, volatility 0, penaltySkill 0.
/// Ratings are synthetic: use only in tests that do not depend on real team strength.
[[nodiscard]] std::vector<core::Team> makeTestTeams();

}  // namespace eurosim::testing

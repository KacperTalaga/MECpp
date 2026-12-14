#pragma once

#include "eurosim/core/team.hpp"
#include "eurosim/model/model_params.hpp"

namespace eurosim::model {

/// Strength of a team in one match, in Elo points:
/// currentElo + formOffset + (isHost ? hostBonus : 0).
[[nodiscard]] double effectiveElo(const core::Team& team, const core::TeamState& state,
                                  const ModelParams& params);

/// Expected goals of both teams in 90 minutes.
struct ExpectedGoals {
    double a;
    double b;
};

/// a = mu * exp(beta * d / 400), b = mu * exp(-beta * d / 400).
/// @param eloDiff effective Elo of A minus effective Elo of B
[[nodiscard]] ExpectedGoals expectedGoals(double eloDiff, double mu, double beta);

}  // namespace eurosim::model

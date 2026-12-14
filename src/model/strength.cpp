#include "eurosim/model/strength.hpp"

#include <cmath>

namespace eurosim::model {

namespace {

inline constexpr double kEloScale = 400.0;

}  // namespace

double effectiveElo(const core::Team& team, const core::TeamState& state,
                    const ModelParams& params) {
    return state.currentElo + state.formOffset + (team.isHost ? params.hostBonus : 0.0);
}

ExpectedGoals expectedGoals(double eloDiff, double mu, double beta) {
    const double exponent = beta * eloDiff / kEloScale;
    return ExpectedGoals{mu * std::exp(exponent), mu * std::exp(-exponent)};
}

}  // namespace eurosim::model

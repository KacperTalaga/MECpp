#include "eurosim/model/elo_rating_updater.hpp"

#include <cmath>
#include <cstdlib>

namespace eurosim::model {

namespace {

inline constexpr double kEloScale = 400.0;
inline constexpr double kWin = 1.0;
inline constexpr double kDraw = 0.5;
inline constexpr double kLoss = 0.0;
// World Football Elo goal-difference index.
inline constexpr double kTwoGoalMultiplier = 1.5;
inline constexpr double kThreeGoalMultiplier = 1.75;
inline constexpr double kExtraGoalStep = 1.0 / 8.0;

}  // namespace

EloRatingUpdater::EloRatingUpdater(ModelParams params) : params_(params) {}

core::TeamState EloRatingUpdater::initialState(const core::Team& team, core::Rng& rng) const {
    return core::TeamState{team.elo, rng.normal(0.0, team.volatility)};
}

void EloRatingUpdater::update(const core::MatchResult& result, const core::Team& a,
                              const core::Team& b, core::TeamState& stateA,
                              core::TeamState& stateB) const {
    if (!params_.dynamicElo) {
        return;
    }
    const double eloA = stateA.currentElo + (a.isHost ? params_.hostBonus : 0.0);
    const double eloB = stateB.currentElo + (b.isHost ? params_.hostBonus : 0.0);
    const double expected = expectedResult(eloA - eloB);

    // Goals include extra time; a match decided on penalties is a draw.
    double actual = kDraw;
    if (result.goalsA > result.goalsB) {
        actual = kWin;
    } else if (result.goalsA < result.goalsB) {
        actual = kLoss;
    }

    const double delta =
        params_.eloK * goalMultiplier(result.goalsA - result.goalsB) * (actual - expected);
    stateA.currentElo += delta;
    stateB.currentElo -= delta;
}

double EloRatingUpdater::expectedResult(double eloDiff) {
    return 1.0 / (std::pow(10.0, -eloDiff / kEloScale) + 1.0);
}

double EloRatingUpdater::goalMultiplier(int goalDiff) {
    const int n = std::abs(goalDiff);
    if (n <= 1) {
        return 1.0;
    }
    if (n == 2) {
        return kTwoGoalMultiplier;
    }
    return kThreeGoalMultiplier + (n - 3) * kExtraGoalStep;
}

}  // namespace eurosim::model

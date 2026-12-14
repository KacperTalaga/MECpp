#pragma once

#include "eurosim/core/interfaces.hpp"
#include "eurosim/core/match.hpp"
#include "eurosim/core/rng.hpp"
#include "eurosim/core/team.hpp"
#include "eurosim/model/model_params.hpp"

namespace eurosim::model {

/// Per-run team state: form drawn once per tournament and dynamic World Football Elo updates
/// (design doc, section 6.3). Stateless in its const methods: safe to share between threads.
class EloRatingUpdater final : public core::IRatingUpdater {
public:
    explicit EloRatingUpdater(ModelParams params);

    /// {team.elo, rng.normal(0, team.volatility)}; formOffset is exactly 0 for volatility 0.
    [[nodiscard]] core::TeamState initialState(const core::Team& team,
                                               core::Rng& rng) const override;

    /// No-op when dynamic Elo is off. Otherwise dR = eloK * G * (W - W_e); A gains dR,
    /// B loses it. W_e uses currentElo plus the host bonus, but NOT the form offset.
    /// A shoot-out counts as a draw (W = 0.5), as on eloratings.net.
    void update(const core::MatchResult& result, const core::Team& a, const core::Team& b,
                core::TeamState& stateA, core::TeamState& stateB) const override;

    /// Elo expected result of A: 1 / (10^(-d/400) + 1), d = Elo of A minus Elo of B.
    [[nodiscard]] static double expectedResult(double eloDiff);

    /// Goal-difference multiplier G: |n| <= 1 -> 1, 2 -> 1.5, 3 -> 1.75, n >= 4 -> 1.75 + (n-3)/8.
    [[nodiscard]] static double goalMultiplier(int goalDiff);

private:
    ModelParams params_;
};

}  // namespace eurosim::model

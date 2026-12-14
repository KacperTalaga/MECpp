#pragma once

#include "eurosim/core/interfaces.hpp"
#include "eurosim/core/match.hpp"
#include "eurosim/core/rng.hpp"
#include "eurosim/model/model_params.hpp"
#include "eurosim/model/penalty_shootout_model.hpp"

namespace eurosim::model {

/// Match model suggested by the project brief: the match is split into 6 quarter-hours and in
/// each one a team scores at most one goal, with probability p = 1 - exp(-lambda / 6).
/// lambda comes from expectedGoals() with quarterBeta, calibrated separately because the
/// one-goal-per-quarter cap changes the score distribution. A drawn knockout match gets two
/// more quarter-hours of extra time, then penalties.
/// Stateless in play(): one instance can be shared by all simulating threads.
class QuarterHourMatchModel final : public core::IMatchSimulator {
public:
    explicit QuarterHourMatchModel(ModelParams params);

    [[nodiscard]] core::MatchResult play(const core::MatchContext& context, int matchNumber,
                                         core::Rng& rng) const override;

private:
    ModelParams params_;
    PenaltyShootoutModel penalties_;
};

}  // namespace eurosim::model

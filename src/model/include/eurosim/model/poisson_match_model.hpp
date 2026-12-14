#pragma once

#include "eurosim/core/interfaces.hpp"
#include "eurosim/core/match.hpp"
#include "eurosim/core/rng.hpp"
#include "eurosim/model/model_params.hpp"
#include "eurosim/model/penalty_shootout_model.hpp"

namespace eurosim::model {

/// Default match model: each team's goals are drawn from an independent Poisson distribution
/// whose mean depends on the effective Elo difference (design doc, section 6.2).
/// A drawn knockout match gets extra time (Poisson(lambda / 3) per team), then penalties.
/// Stateless in play(): one instance can be shared by all simulating threads.
class PoissonMatchModel final : public core::IMatchSimulator {
public:
    explicit PoissonMatchModel(ModelParams params);

    [[nodiscard]] core::MatchResult play(const core::MatchContext& context, int matchNumber,
                                         core::Rng& rng) const override;

private:
    ModelParams params_;
    PenaltyShootoutModel penalties_;
};

}  // namespace eurosim::model

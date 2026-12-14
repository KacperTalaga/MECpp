#pragma once

#include "eurosim/core/match.hpp"
#include "eurosim/core/rng.hpp"
#include "eurosim/core/team.hpp"
#include "eurosim/model/model_params.hpp"

namespace eurosim::model {

/// Penalty shoot-out: 5 rounds with A kicking first, ended early as soon as one side can no
/// longer catch up, then sudden-death rounds until one side scores and the other misses.
/// Stateless: safe to share between threads.
class PenaltyShootoutModel {
public:
    explicit PenaltyShootoutModel(ModelParams params);

    /// Probability that a kick is scored:
    /// clamp(penaltyBaseRate + w * shooterSkill - w * keeperTeamSkill, 0.5, 0.95),
    /// w = penaltySkillWeight.
    [[nodiscard]] double conversionProbability(double shooterSkill, double keeperTeamSkill) const;

    /// Plays a shoot-out; the result never ends level.
    [[nodiscard]] core::PenaltyShootout shoot(const core::Team& a, const core::Team& b,
                                              core::Rng& rng) const;

private:
    ModelParams params_;
};

}  // namespace eurosim::model

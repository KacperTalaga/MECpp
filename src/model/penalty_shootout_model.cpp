#include "eurosim/model/penalty_shootout_model.hpp"

#include <algorithm>

namespace eurosim::model {

namespace {

inline constexpr double kMinConversion = 0.5;
inline constexpr double kMaxConversion = 0.95;
inline constexpr int kRegularRounds = 5;

}  // namespace

PenaltyShootoutModel::PenaltyShootoutModel(ModelParams params) : params_(params) {}

double PenaltyShootoutModel::conversionProbability(double shooterSkill,
                                                   double keeperTeamSkill) const {
    const double w = params_.penaltySkillWeight;
    const double p = params_.penaltyBaseRate + w * shooterSkill - w * keeperTeamSkill;
    return std::clamp(p, kMinConversion, kMaxConversion);
}

core::PenaltyShootout PenaltyShootoutModel::shoot(const core::Team& a, const core::Team& b,
                                                  core::Rng& rng) const {
    const double pA = conversionProbability(a.penaltySkill, b.penaltySkill);
    const double pB = conversionProbability(b.penaltySkill, a.penaltySkill);
    core::PenaltyShootout score;

    int kicksLeftA = kRegularRounds;
    int kicksLeftB = kRegularRounds;
    // True when one side can no longer catch up even by scoring all its remaining kicks.
    const auto decided = [&] {
        return score.goalsA > score.goalsB + kicksLeftB || score.goalsB > score.goalsA + kicksLeftA;
    };
    for (int round = 0; round < kRegularRounds; ++round) {
        score.goalsA += rng.bernoulli(pA) ? 1 : 0;
        --kicksLeftA;
        if (decided()) {
            return score;
        }
        score.goalsB += rng.bernoulli(pB) ? 1 : 0;
        --kicksLeftB;
        if (decided()) {
            return score;
        }
    }

    // Sudden death: both teams kick once per round.
    while (score.goalsA == score.goalsB) {
        score.goalsA += rng.bernoulli(pA) ? 1 : 0;
        score.goalsB += rng.bernoulli(pB) ? 1 : 0;
    }
    return score;
}

}  // namespace eurosim::model

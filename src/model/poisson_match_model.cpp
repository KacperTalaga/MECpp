#include "eurosim/model/poisson_match_model.hpp"

#include "eurosim/model/strength.hpp"

namespace eurosim::model {

namespace {

/// Extra time is 30 minutes, a third of the regular 90.
inline constexpr double kExtraTimeFraction = 1.0 / 3.0;

}  // namespace

PoissonMatchModel::PoissonMatchModel(ModelParams params) : params_(params), penalties_(params) {}

core::MatchResult PoissonMatchModel::play(const core::MatchContext& context, int matchNumber,
                                          core::Rng& rng) const {
    const double diff = effectiveElo(context.a, context.stateA, params_) -
                        effectiveElo(context.b, context.stateB, params_);
    const ExpectedGoals lambda = expectedGoals(diff, params_.mu, params_.beta);

    core::MatchResult result;
    result.matchNumber = matchNumber;
    result.stage = context.stage;
    result.teamA = context.a.id;
    result.teamB = context.b.id;
    // Draw order (A, then B) is fixed so that results are reproducible.
    result.goalsA = rng.poisson(lambda.a);
    result.goalsB = rng.poisson(lambda.b);

    if (context.knockout && result.isDraw()) {
        result.extraTime = true;
        result.goalsA += rng.poisson(lambda.a * kExtraTimeFraction);
        result.goalsB += rng.poisson(lambda.b * kExtraTimeFraction);
        if (result.isDraw()) {
            result.penalties = penalties_.shoot(context.a, context.b, rng);
        }
    }
    return result;
}

}  // namespace eurosim::model

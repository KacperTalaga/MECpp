#include "eurosim/model/quarter_hour_match_model.hpp"

#include "eurosim/model/strength.hpp"

#include <cmath>

namespace eurosim::model {

namespace {

inline constexpr int kQuartersPerMatch = 6;
inline constexpr int kExtraTimeQuarters = 2;

}  // namespace

QuarterHourMatchModel::QuarterHourMatchModel(ModelParams params)
    : params_(params), penalties_(params) {}

core::MatchResult QuarterHourMatchModel::play(const core::MatchContext& context, int matchNumber,
                                              core::Rng& rng) const {
    const double diff = effectiveElo(context.a, context.stateA, params_) -
                        effectiveElo(context.b, context.stateB, params_);
    const ExpectedGoals lambda = expectedGoals(diff, params_.mu, params_.quarterBeta);
    const double pA = 1.0 - std::exp(-lambda.a / kQuartersPerMatch);
    const double pB = 1.0 - std::exp(-lambda.b / kQuartersPerMatch);

    core::MatchResult result;
    result.matchNumber = matchNumber;
    result.stage = context.stage;
    result.teamA = context.a.id;
    result.teamB = context.b.id;

    // Draw order (A, then B, quarter by quarter) is fixed so that results are reproducible.
    const auto playQuarters = [&](int quarters) {
        for (int q = 0; q < quarters; ++q) {
            result.goalsA += rng.bernoulli(pA) ? 1 : 0;
            result.goalsB += rng.bernoulli(pB) ? 1 : 0;
        }
    };
    playQuarters(kQuartersPerMatch);

    if (context.knockout && result.isDraw()) {
        result.extraTime = true;
        playQuarters(kExtraTimeQuarters);
        if (result.isDraw()) {
            result.penalties = penalties_.shoot(context.a, context.b, rng);
        }
    }
    return result;
}

}  // namespace eurosim::model

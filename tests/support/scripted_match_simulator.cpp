#include "eurosim/testing/scripted_match_simulator.hpp"

#include <utility>

namespace eurosim::testing {

namespace {

inline constexpr core::PenaltyShootout kDefaultShootout{.goalsA = 5, .goalsB = 4};

}  // namespace

ScriptedMatchSimulator::ScriptedMatchSimulator(std::map<int, ScriptedScore> byMatchNumber)
    : byMatchNumber_(std::move(byMatchNumber)) {}

core::MatchResult ScriptedMatchSimulator::play(const core::MatchContext& context, int matchNumber,
                                               core::Rng& /*rng*/) const {
    core::MatchResult result{.matchNumber = matchNumber,
                             .stage = context.stage,
                             .teamA = context.a.id,
                             .teamB = context.b.id};

    if (const auto it = byMatchNumber_.find(matchNumber); it != byMatchNumber_.end()) {
        result.goalsA = it->second.goalsA;
        result.goalsB = it->second.goalsB;
        result.extraTime = it->second.extraTime;
        result.penalties = it->second.penalties;
        return result;
    }

    const double strengthA = context.stateA.currentElo + context.stateA.formOffset;
    const double strengthB = context.stateB.currentElo + context.stateB.formOffset;
    if (strengthA > strengthB) {
        result.goalsA = 1;
    } else if (strengthB > strengthA) {
        result.goalsB = 1;
    } else if (context.knockout) {
        result.goalsA = 1;
        result.goalsB = 1;
        result.extraTime = true;
        result.penalties = kDefaultShootout;
    }
    return result;
}

}  // namespace eurosim::testing

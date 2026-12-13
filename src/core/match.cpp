#include "eurosim/core/match.hpp"

#include <cassert>

namespace eurosim::core {

namespace {

inline constexpr int kLastRoundOf16Match = 44;
inline constexpr int kLastQuarterFinalMatch = 48;
inline constexpr int kLastSemiFinalMatch = 50;

}  // namespace

bool MatchResult::isDraw() const {
    return goalsA == goalsB;
}

TeamId MatchResult::winner() const {
    if (!isDraw()) {
        return goalsA > goalsB ? teamA : teamB;
    }
    assert(penalties.has_value() && "a drawn match has no winner without penalties");
    assert(penalties->goalsA != penalties->goalsB && "a shoot-out cannot end level");
    return penalties->goalsA > penalties->goalsB ? teamA : teamB;
}

Stage stageOfMatch(int matchNumber) {
    assert(matchNumber >= 1 && matchNumber <= kMatchCount);
    if (matchNumber <= kGroupMatchCount) {
        return Stage::Group;
    }
    if (matchNumber <= kLastRoundOf16Match) {
        return Stage::RoundOf16;
    }
    if (matchNumber <= kLastQuarterFinalMatch) {
        return Stage::QuarterFinal;
    }
    if (matchNumber <= kLastSemiFinalMatch) {
        return Stage::SemiFinal;
    }
    return Stage::Final;
}

}  // namespace eurosim::core

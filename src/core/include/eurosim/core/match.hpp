#pragma once

#include "eurosim/core/team.hpp"
#include "eurosim/core/types.hpp"

#include <array>
#include <optional>
#include <string_view>

namespace eurosim::core {

/// Score of a penalty shoot-out.
struct PenaltyShootout {
    int goalsA = 0;
    int goalsB = 0;
};

/// Result of one played (or fixed) match. Goals include extra time but not penalties.
struct MatchResult {
    int matchNumber = 0;  ///< UEFA match number, 1–51
    Stage stage = Stage::Group;
    TeamId teamA = 0;
    TeamId teamB = 0;
    int goalsA = 0;
    int goalsB = 0;
    bool extraTime = false;                      ///< true if the match went to extra time
    std::optional<PenaltyShootout> penalties{};  ///< set only when decided by a shoot-out

    /// True when both teams scored the same number of goals (penalties are ignored).
    [[nodiscard]] bool isDraw() const;

    /// Winning team; a shoot-out decides a drawn match.
    /// Precondition (assert): !isDraw() || penalties.
    [[nodiscard]] TeamId winner() const;
};

/// Everything a match simulator needs to know about a fixture.
struct MatchContext {
    const Team& a;
    const Team& b;
    const TeamState& stateA;
    const TeamState& stateB;
    Stage stage;
    bool knockout;  ///< true if the match must produce a winner
};

/// Stage of a UEFA match number: 1–36 Group, 37–44 RoundOf16, 45–48 QuarterFinal,
/// 49–50 SemiFinal, 51 Final. Precondition (assert): 1 <= matchNumber <= kMatchCount.
[[nodiscard]] Stage stageOfMatch(int matchNumber);

/// A point on the odds timeline: the state of the tournament after match lastMatchNumber.
struct TimelineCutoff {
    std::string_view label;
    int lastMatchNumber;
};

/// Cut-off points of the odds timeline.
/// UEFA EURO 2024 match numbers are chronological: matches 1–12 are matchday 1,
/// 13–24 matchday 2, 25–36 matchday 3 (to be confirmed by person B against the official schedule).
inline constexpr std::array<TimelineCutoff, 7> kTimelineCutoffs{
    {{"start", 0}, {"MD1", 12}, {"MD2", 24}, {"MD3", 36}, {"R16", 44}, {"QF", 48}, {"SF", 50}}};

}  // namespace eurosim::core

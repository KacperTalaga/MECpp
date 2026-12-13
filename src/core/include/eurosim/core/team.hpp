#pragma once

#include "eurosim/core/types.hpp"

#include <string>

namespace eurosim::core {

/// Static description of a national team, read from the input data.
/// Invariant used by every module: teams[i].id == i and
/// i == groupIndex(group) * kTeamsPerGroup + (groupPosition - 1).
struct Team {
    TeamId id = 0;
    std::string code{};         ///< three-letter code, e.g. "GER"
    std::string name{};         ///< display name, e.g. "Germany"
    char group = 'A';           ///< group letter 'A'–'F'
    int groupPosition = 1;      ///< position in the group draw, 1–4
    double elo = 0.0;           ///< Elo rating before the tournament
    bool isHost = false;        ///< true for the host nation
    double volatility = 0.0;    ///< standard deviation of the per-run form offset, in Elo points
    double penaltySkill = 0.0;  ///< shoot-out skill adjustment (0 = average)
};

/// Mutable per-run state of a team; lives on the simulating thread's stack.
struct TeamState {
    double currentElo = 0.0;  ///< Elo rating, updated after each match when dynamic Elo is on
    double formOffset = 0.0;  ///< per-run form offset in Elo points, drawn once per tournament
};

}  // namespace eurosim::core

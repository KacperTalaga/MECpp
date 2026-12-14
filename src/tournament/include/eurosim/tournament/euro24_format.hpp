#pragma once

#include "eurosim/core/types.hpp"

#include <array>
#include <string_view>

namespace eurosim::tournament {

/// One group-stage match: which draw positions of which group meet in which matchday.
/// positionA / positionB follow the orientation of the official schedule (home side first).
struct GroupFixture {
    int matchNumber;  ///< UEFA match number, 1–36
    int group;        ///< group index, 0 (A) … 5 (F)
    int matchday;     ///< 1–3
    int positionA;    ///< draw position (1–4) of the team listed first
    int positionB;    ///< draw position (1–4) of the team listed second
};

/// Group-stage schedule transcribed from the official UEFA EURO 2024 match schedule
/// (source in euro24_format.cpp). Sorted by matchNumber.
extern const std::array<GroupFixture, core::kGroupMatchCount> kGroupFixtures;

/// How a round-of-16 slot is filled from the group stage.
enum class SlotKind { Winner, RunnerUp, ThirdPlace };

/// A round-of-16 slot, e.g. "1A" = {Winner, 0}. group is ignored for ThirdPlace:
/// third-placed opponents come from kThirdPlaceAllocations.
struct Slot {
    SlotKind kind;
    int group;
};

/// A round-of-16 match and the group-stage slots that fill it.
struct RoundOf16Match {
    int matchNumber;
    Slot a;
    Slot b;
};

/// Round of 16, matches 37–44, sorted by matchNumber.
extern const std::array<RoundOf16Match, 8> kRoundOf16;

/// A knockout match played by the winners of two earlier matches.
struct FeederMatch {
    int matchNumber;
    int winnerOfA;  ///< match number whose winner is listed first
    int winnerOfB;  ///< match number whose winner is listed second
};

/// Quarter-finals, matches 45–48, sorted by matchNumber.
extern const std::array<FeederMatch, 4> kQuarterFinals;
/// Semi-finals, matches 49–50, sorted by matchNumber.
extern const std::array<FeederMatch, 2> kSemiFinals;
/// Final, match 51.
extern const FeederMatch kFinal;

/// Third-placed opponents of group winners 1B, 1C, 1E, 1F for one combination of qualifying groups.
struct ThirdPlaceAllocation {
    std::string_view groups;                  ///< the 4 qualifying groups, sorted, e.g. "CDEF"
    std::array<char, 4> opponentsOf1B1C1E1F;  ///< group letter of the third-placed opponent
};

/// All 15 combinations, transcribed from the UEFA EURO 2024 regulations annex
/// (source in euro24_format.cpp). Sorted by groups.
extern const std::array<ThirdPlaceAllocation, 15> kThirdPlaceAllocations;

}  // namespace eurosim::tournament

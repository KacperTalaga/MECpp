#pragma once

#include <cassert>
#include <cstdint>

namespace eurosim::core {

/// Index of a team in the tournament's team vector (0 … kTeamCount - 1).
/// std::uint16_t, not std::uint8_t: Catch2 and iostreams print uint8_t as a character.
using TeamId = std::uint16_t;

/// Number of teams in the UEFA EURO 2024 format.
inline constexpr int kTeamCount = 24;
/// Number of groups (A–F).
inline constexpr int kGroupCount = 6;
/// Number of teams in each group.
inline constexpr int kTeamsPerGroup = 4;
/// Number of group-stage matches (6 groups x 6 matches), numbered 1–36.
inline constexpr int kGroupMatchCount = 36;
/// Total number of matches in the tournament, numbered 1–51.
inline constexpr int kMatchCount = 51;

/// Stage of the tournament. As a "furthest stage reached" value, Group means
/// the team was eliminated in the group stage.
enum class Stage : std::uint8_t { Group, RoundOf16, QuarterFinal, SemiFinal, Final };

/// Maps a group letter to its index: 'A' -> 0 … 'F' -> 5.
[[nodiscard]] constexpr int groupIndex(char group) {
    assert(group >= 'A' && group < 'A' + kGroupCount);
    return group - 'A';
}

/// Maps a group index to its letter: 0 -> 'A' … 5 -> 'F'.
[[nodiscard]] constexpr char groupLetter(int index) {
    assert(index >= 0 && index < kGroupCount);
    return static_cast<char>('A' + index);
}

}  // namespace eurosim::core

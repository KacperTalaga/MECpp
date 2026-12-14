#include "eurosim/tournament/euro24_format.hpp"

namespace eurosim::tournament {

namespace {

inline constexpr int kGroupA = 0;
inline constexpr int kGroupB = 1;
inline constexpr int kGroupC = 2;
inline constexpr int kGroupD = 3;
inline constexpr int kGroupE = 4;
inline constexpr int kGroupF = 5;

}  // namespace

// Source: UEFA EURO 2024 official match schedule (version published after the final draw,
// December 2023), e.g.
// https://www.fussballnationalmannschaft.net/wp-content/uploads/2023/12/uefa_euro_2024_match_schedule-1.pdf
// Draw positions: A GER SCO HUN SUI, B ESP CRO ITA ALB, C SVN DEN SRB ENG,
// D POL NED AUT FRA, E BEL SVK ROU UKR, F TUR GEO POR CZE.
// Match numbers are grouped by matchday but are not strictly chronological within a matchday.
const std::array<GroupFixture, core::kGroupMatchCount> kGroupFixtures{{
    // Matchday 1
    {1, kGroupA, 1, 1, 2},   // GER - SCO
    {2, kGroupA, 1, 3, 4},   // HUN - SUI
    {3, kGroupB, 1, 1, 2},   // ESP - CRO
    {4, kGroupB, 1, 3, 4},   // ITA - ALB
    {5, kGroupC, 1, 3, 4},   // SRB - ENG
    {6, kGroupC, 1, 1, 2},   // SVN - DEN
    {7, kGroupD, 1, 1, 2},   // POL - NED
    {8, kGroupD, 1, 3, 4},   // AUT - FRA
    {9, kGroupE, 1, 1, 2},   // BEL - SVK
    {10, kGroupE, 1, 3, 4},  // ROU - UKR
    {11, kGroupF, 1, 1, 2},  // TUR - GEO
    {12, kGroupF, 1, 3, 4},  // POR - CZE
    // Matchday 2
    {13, kGroupA, 2, 2, 4},  // SCO - SUI
    {14, kGroupA, 2, 1, 3},  // GER - HUN
    {15, kGroupB, 2, 2, 4},  // CRO - ALB
    {16, kGroupB, 2, 1, 3},  // ESP - ITA
    {17, kGroupC, 2, 2, 4},  // DEN - ENG
    {18, kGroupC, 2, 1, 3},  // SVN - SRB
    {19, kGroupD, 2, 1, 3},  // POL - AUT
    {20, kGroupD, 2, 2, 4},  // NED - FRA
    {21, kGroupE, 2, 2, 4},  // SVK - UKR
    {22, kGroupE, 2, 1, 3},  // BEL - ROU
    {23, kGroupF, 2, 1, 3},  // TUR - POR
    {24, kGroupF, 2, 2, 4},  // GEO - CZE
    // Matchday 3
    {25, kGroupA, 3, 4, 1},  // SUI - GER
    {26, kGroupA, 3, 2, 3},  // SCO - HUN
    {27, kGroupB, 3, 4, 1},  // ALB - ESP
    {28, kGroupB, 3, 2, 3},  // CRO - ITA
    {29, kGroupC, 3, 4, 1},  // ENG - SVN
    {30, kGroupC, 3, 2, 3},  // DEN - SRB
    {31, kGroupD, 3, 2, 3},  // NED - AUT
    {32, kGroupD, 3, 4, 1},  // FRA - POL
    {33, kGroupE, 3, 2, 3},  // SVK - ROU
    {34, kGroupE, 3, 4, 1},  // UKR - BEL
    {35, kGroupF, 3, 2, 3},  // GEO - POR
    {36, kGroupF, 3, 4, 1},  // CZE - TUR
}};

// Source: official match schedule (as above).
const std::array<RoundOf16Match, 8> kRoundOf16{{
    {37, {SlotKind::Winner, kGroupA}, {SlotKind::RunnerUp, kGroupC}},
    {38, {SlotKind::RunnerUp, kGroupA}, {SlotKind::RunnerUp, kGroupB}},
    {39, {SlotKind::Winner, kGroupB}, {SlotKind::ThirdPlace, 0}},  // 3A/D/E/F
    {40, {SlotKind::Winner, kGroupC}, {SlotKind::ThirdPlace, 0}},  // 3D/E/F
    {41, {SlotKind::Winner, kGroupF}, {SlotKind::ThirdPlace, 0}},  // 3A/B/C
    {42, {SlotKind::RunnerUp, kGroupD}, {SlotKind::RunnerUp, kGroupE}},
    {43, {SlotKind::Winner, kGroupE}, {SlotKind::ThirdPlace, 0}},  // 3A/B/C/D
    {44, {SlotKind::Winner, kGroupD}, {SlotKind::RunnerUp, kGroupF}},
}};

// Source: official match schedule (as above). Note: 47 is W43-W44 and 48 is W40-W38;
// the first draft of the design document had these two swapped.
const std::array<FeederMatch, 4> kQuarterFinals{{
    {45, 39, 37},
    {46, 41, 42},
    {47, 43, 44},
    {48, 40, 38},
}};

const std::array<FeederMatch, 2> kSemiFinals{{
    {49, 45, 46},
    {50, 47, 48},
}};

const FeederMatch kFinal{51, 49, 50};

// Source: Regulations of the UEFA European Football Championship 2022-24, Annex
// (combinations of third-placed teams), as reproduced in
// https://en.wikipedia.org/wiki/UEFA_Euro_2024_knockout_stage
// Columns: third-placed opponent of 1B, 1C, 1E, 1F.
const std::array<ThirdPlaceAllocation, 15> kThirdPlaceAllocations{{
    {"ABCD", {'A', 'D', 'B', 'C'}},
    {"ABCE", {'A', 'E', 'B', 'C'}},
    {"ABCF", {'A', 'F', 'B', 'C'}},
    {"ABDE", {'D', 'E', 'A', 'B'}},
    {"ABDF", {'D', 'F', 'A', 'B'}},
    {"ABEF", {'E', 'F', 'B', 'A'}},
    {"ACDE", {'E', 'D', 'C', 'A'}},
    {"ACDF", {'F', 'D', 'C', 'A'}},
    {"ACEF", {'E', 'F', 'C', 'A'}},
    {"ADEF", {'E', 'F', 'D', 'A'}},
    {"BCDE", {'E', 'D', 'B', 'C'}},
    {"BCDF", {'F', 'D', 'C', 'B'}},
    {"BCEF", {'F', 'E', 'C', 'B'}},
    {"BDEF", {'F', 'E', 'D', 'B'}},
    {"CDEF", {'F', 'E', 'D', 'C'}},
}};

}  // namespace eurosim::tournament

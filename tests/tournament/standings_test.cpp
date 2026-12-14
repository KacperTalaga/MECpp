#include "eurosim/testing/test_teams.hpp"
#include "eurosim/tournament/standings.hpp"
#include "tournament_test_helpers.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>

namespace core = eurosim::core;
using eurosim::testing::makeTestTeams;
using eurosim::tournament::computeRow;
using eurosim::tournament::rankGroup;
using namespace eurosim::tournament_test;

namespace {

inline constexpr int kGroupA = 0;
inline constexpr int kGroupC = 2;
inline constexpr int kGroupE = 4;

}  // namespace

// Group A fixture order (kGroupFixtures): 1 A–B, 2 C–D, 13 B–D, 14 A–C, 25 D–A, 26 B–C,
// where A–D are draw positions 1–4 (GER, SCO, HUN, SUI).

TEST_CASE("Row counts points, goals and results only among the given teams",
          "[tournament][tiebreak]") {
    const auto matches = groupMatches(kGroupA, {{{2, 1}, {0, 0}, {1, 1}, {0, 3}, {1, 0}, {2, 2}}});
    const auto all = groupTeams(kGroupA);
    const auto row = computeRow(GER, matches, all);
    REQUIRE(row.played == 3);
    REQUIRE(row.wins == 1);
    REQUIRE(row.losses == 2);
    REQUIRE(row.goalsFor == 2);
    REQUIRE(row.goalsAgainst == 5);
    REQUIRE(row.points() == 3);
    REQUIRE(row.goalDiff() == -3);

    const std::array<core::TeamId, 2> pair{GER, SCO};
    const auto h2h = computeRow(GER, matches, pair);
    REQUIRE(h2h.played == 1);
    REQUIRE(h2h.points() == 3);
}

TEST_CASE("Points decide when nobody is tied", "[tournament][tiebreak]") {
    const auto teams = makeTestTeams();
    // A wins all, B beats D and C, C beats D.
    const auto matches = groupMatches(kGroupA, {{{1, 0}, {1, 0}, {1, 0}, {1, 0}, {0, 1}, {1, 0}}});
    REQUIRE(rankGroup(groupTeams(kGroupA), matches, teams) ==
            std::array<core::TeamId, 4>{GER, SCO, HUN, SUI});
}

TEST_CASE("Head-to-head breaks a two-way tie before goal difference", "[tournament][tiebreak]") {
    const auto teams = makeTestTeams();
    // A–B 0–5, C–D 1–0, B–D 5–0, A–C 1–0, D–A 0–0, B–C 0–1.
    // B and C on 6 pts; C beat B, although B has the better overall GD (+9 vs +1). A 4, D 1.
    const auto matches = groupMatches(kGroupA, {{{0, 5}, {1, 0}, {5, 0}, {1, 0}, {0, 0}, {0, 1}}});
    REQUIRE(rankGroup(groupTeams(kGroupA), matches, teams) ==
            std::array<core::TeamId, 4>{HUN, SCO, GER, SUI});
}

TEST_CASE("Reapplied head-to-head separates the remaining pair", "[tournament][tiebreak]") {
    const auto teams = makeTestTeams();
    // A–B 1–0, C–D 1–0, B–D 1–2, A–C 1–0, D–A 0–2, B–C 1–0.
    // A 9 pts. B, C, D 3 pts. Mini-league B/C/D: all 3 pts, GD 0; goals: B 2, C 1, D 2 -> C last.
    // Reapply to {B, D}: D beat B 2–1 -> D above B, although B has the better overall GD (-1 vs -2).
    const auto matches = groupMatches(kGroupA, {{{1, 0}, {1, 0}, {1, 2}, {1, 0}, {0, 2}, {1, 0}}});
    REQUIRE(rankGroup(groupTeams(kGroupA), matches, teams) ==
            std::array<core::TeamId, 4>{GER, SUI, SCO, HUN});
}

TEST_CASE("EURO 2024 group E: four-way tie on points", "[tournament][tiebreak]") {
    const auto teams = makeTestTeams();
    // Real results in fixture order: BEL–SVK 0–1, ROU–UKR 3–0, SVK–UKR 1–2, BEL–ROU 2–0,
    // SVK–ROU 1–1, UKR–BEL 0–0.
    // Everyone 4 pts; h2h = whole group: GD ROU +1, BEL +1, SVK 0, UKR -2; goals ROU 4 > BEL 2.
    // Expected (real): ROU, BEL, SVK, UKR — a pairwise h2h comparison would wrongly put BEL above
    // ROU (BEL beat ROU 2–0).
    const auto matches = groupMatches(kGroupE, {{{0, 1}, {3, 0}, {1, 2}, {2, 0}, {1, 1}, {0, 0}}});
    REQUIRE(rankGroup(groupTeams(kGroupE), matches, teams) ==
            std::array<core::TeamId, 4>{ROU, BEL, SVK, UKR});
}

TEST_CASE("EURO 2024 group C: DEN above SVN via Elo instead of fair play",
          "[tournament][tiebreak]") {
    // Real results in fixture order: SRB–ENG 0–1, SVN–DEN 1–1, DEN–ENG 1–1, SVN–SRB 1–1,
    // ENG–SVN 0–0, DEN–SRB 0–0.
    // DEN and SVN are equal through (f). In reality fair play (h) decided; we skip (h) and use
    // rule (i), the higher pre-tournament Elo. This test passes only because DEN's Elo > SVN's —
    // it does NOT prove any fair play logic.
    // makeTestTeams() gives SVN (id 8) a HIGHER Elo than DEN (id 9), so set it as in reality:
    auto teams = makeTestTeams();
    teams[DEN].elo = 1850;
    teams[SVN].elo = 1700;
    const auto matches = groupMatches(kGroupC, {{{0, 1}, {1, 1}, {1, 1}, {1, 1}, {0, 0}, {0, 0}}});
    REQUIRE(rankGroup(groupTeams(kGroupC), matches, teams) ==
            std::array<core::TeamId, 4>{ENG, DEN, SVN, SRB});
}

TEST_CASE("Complete tie falls back to Elo then team code", "[tournament][tiebreak]") {
    const auto allDraws = groupMatches(kGroupA, {{{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}}});
    auto teams = makeTestTeams();

    SECTION("higher Elo first") {
        teams[HUN].elo = 2100;
        REQUIRE(rankGroup(groupTeams(kGroupA), allDraws, teams) ==
                std::array<core::TeamId, 4>{HUN, GER, SCO, SUI});
    }
    SECTION("equal Elo: alphabetical code") {
        for (const auto id : groupTeams(kGroupA)) {
            teams[id].elo = 1800;
        }
        // GER < HUN < SCO < SUI
        REQUIRE(rankGroup(groupTeams(kGroupA), allDraws, teams) ==
                std::array<core::TeamId, 4>{GER, HUN, SCO, SUI});
    }
}

TEST_CASE("Ranking does not depend on the order of the group teams", "[tournament][tiebreak]") {
    const auto teams = makeTestTeams();
    const auto matches = groupMatches(kGroupE, {{{0, 1}, {3, 0}, {1, 2}, {2, 0}, {1, 1}, {0, 0}}});
    const std::array<core::TeamId, 4> shuffled{UKR, SVK, BEL, ROU};
    REQUIRE(rankGroup(shuffled, matches, teams) ==
            std::array<core::TeamId, 4>{ROU, BEL, SVK, UKR});
}

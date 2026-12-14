#include "eurosim/testing/test_teams.hpp"
#include "eurosim/tournament/third_place.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>

#include "tournament_test_helpers.hpp"

namespace core = eurosim::core;
using eurosim::testing::makeTestTeams;
using eurosim::tournament::allocationFor;
using eurosim::tournament::rankThirds;
using eurosim::tournament::StandingRow;
using eurosim::tournament::thirdPlaceKey;
using namespace eurosim::tournament_test;

namespace {

StandingRow row(core::TeamId team, int wins, int draws, int losses, int goalsFor,
                int goalsAgainst) {
    return StandingRow{.team = team,
                       .played = wins + draws + losses,
                       .wins = wins,
                       .draws = draws,
                       .losses = losses,
                       .goalsFor = goalsFor,
                       .goalsAgainst = goalsAgainst};
}

/// Real EURO 2024 third-placed teams (overall group rows).
std::array<StandingRow, 6> rows2024() {
    return {row(HUN, 1, 0, 2, 2, 5),   // A: 3 pts, GD -3
            row(CRO, 0, 2, 1, 3, 6),   // B: 2 pts, GD -3
            row(SVN, 0, 3, 0, 2, 2),   // C: 3 pts, GD 0
            row(NED, 1, 1, 1, 4, 4),   // D: 4 pts
            row(SVK, 1, 1, 1, 3, 3),   // E: 4 pts
            row(GEO, 1, 1, 1, 4, 4)};  // F: 4 pts
}

}  // namespace

TEST_CASE("Thirds are ranked by points, goal difference, goals, wins, Elo",
          "[tournament][thirds]") {
    const auto teams = makeTestTeams();  // Elo strictly descending by TeamId

    SECTION("points, then goal difference, then goals scored") {
        const std::array<StandingRow, 6> rows{
            row(HUN, 0, 3, 0, 1, 1),   // 3 pts                 -> out
            row(ITA, 1, 1, 1, 3, 3),   // 4 pts GD 0 GF 3       -> 3rd (goals beat SRB)
            row(SRB, 1, 1, 1, 2, 2),   // 4 pts GD 0 GF 2       -> 4th
            row(AUT, 2, 0, 1, 4, 2),   // 6 pts                 -> 1st (points)
            row(ROU, 1, 1, 1, 4, 3),   // 4 pts GD +1           -> 2nd (goal difference)
            row(POR, 0, 2, 1, 2, 3)};  // 2 pts                 -> out
        REQUIRE(rankThirds(rows, teams) == std::array<core::TeamId, 4>{AUT, ROU, ITA, SRB});
    }
    SECTION("wins decide between equal points, goal difference and goals") {
        // HUN (id 2) has a higher Elo than SRB (id 10), but SRB has more wins.
        const std::array<StandingRow, 6> rows{
            row(HUN, 0, 3, 0, 2, 2),   // 3 pts, 0 wins
            row(ITA, 2, 0, 1, 4, 2),   // 6 pts
            row(SRB, 1, 0, 2, 2, 2),   // 3 pts, 1 win, GD 0, GF 2 -> 4th
            row(AUT, 2, 0, 1, 4, 2),   // 6 pts
            row(ROU, 2, 0, 1, 4, 2),   // 6 pts
            row(POR, 0, 1, 2, 0, 3)};  // 1 pt
        REQUIRE(rankThirds(rows, teams)[3] == SRB);
    }
    SECTION("Elo decides a complete tie") {
        // AUT (id 14) has a higher Elo than POR (id 22).
        const std::array<StandingRow, 6> rows{row(HUN, 2, 0, 1, 4, 2), row(ITA, 2, 0, 1, 4, 2),
                                              row(SRB, 2, 0, 1, 4, 2), row(POR, 1, 1, 1, 2, 2),
                                              row(AUT, 1, 1, 1, 2, 2), row(UKR, 0, 0, 3, 0, 5)};
        REQUIRE(rankThirds(rows, teams)[3] == AUT);
    }
    SECTION("team code decides when Elo is equal") {
        auto equalElo = makeTestTeams();
        equalElo[AUT].elo = 1500;
        equalElo[POR].elo = 1500;
        const std::array<StandingRow, 6> rows{row(HUN, 2, 0, 1, 4, 2), row(ITA, 2, 0, 1, 4, 2),
                                              row(SRB, 2, 0, 1, 4, 2), row(POR, 1, 1, 1, 2, 2),
                                              row(AUT, 1, 1, 1, 2, 2), row(UKR, 0, 0, 3, 0, 5)};
        REQUIRE(rankThirds(rows, equalElo)[3] == AUT);  // "AUT" < "POR"
    }
}

TEST_CASE("EURO 2024 thirds produce key CDEF", "[tournament][thirds]") {
    const auto teams = makeTestTeams();
    const auto rows = rows2024();
    // Qualified: NED, SVK, GEO (4 pts) and SVN (3 pts, GD 0); HUN (3 pts, GD -3) and CRO out.
    const auto qualified = rankThirds(rows, teams);
    REQUIRE(thirdPlaceKey(qualified, teams) == "CDEF");
    REQUIRE(qualified[3] == SVN);
}

TEST_CASE("Third-place key is sorted regardless of ranking order", "[tournament][thirds]") {
    const auto teams = makeTestTeams();
    REQUIRE(thirdPlaceKey({GEO, HUN, NED, SVN}, teams) == "ACDF");
    REQUIRE(allocationFor("ACDF").groups == "ACDF");
}

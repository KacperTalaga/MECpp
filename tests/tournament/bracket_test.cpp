#include "eurosim/testing/test_teams.hpp"
#include "eurosim/tournament/bracket.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <utility>

#include "tournament_test_helpers.hpp"

namespace core = eurosim::core;
namespace tournament = eurosim::tournament;
using eurosim::testing::makeTestTeams;
using namespace eurosim::tournament_test;

namespace {

/// Real EURO 2024 final group tables.
std::array<std::array<core::TeamId, 4>, 6> standings2024() {
    return {{{GER, SUI, HUN, SCO},
             {ESP, ITA, CRO, ALB},
             {ENG, DEN, SVN, SRB},
             {AUT, FRA, NED, POL},
             {ROU, BEL, SVK, UKR},
             {POR, TUR, GEO, CZE}}};
}

/// Real qualified thirds (combination CDEF), in third-place ranking order.
std::array<core::TeamId, 4> thirds2024() {
    return {NED, GEO, SVK, SVN};
}

std::pair<core::TeamId, core::TeamId> pairOf(const tournament::Fixture& f) {
    return {f.teamA, f.teamB};
}

}  // namespace

TEST_CASE("Round of 16 reproduces EURO 2024 pairings", "[tournament][bracket]") {
    const auto teams = makeTestTeams();
    const auto r16 = tournament::roundOf16Fixtures(standings2024(), thirds2024(), teams);
    REQUIRE(pairOf(r16[0]) == std::pair{GER, DEN});  // 37: 1A–2C
    REQUIRE(pairOf(r16[1]) == std::pair{SUI, ITA});  // 38: 2A–2B
    REQUIRE(pairOf(r16[2]) == std::pair{ESP, GEO});  // 39: 1B–3F
    REQUIRE(pairOf(r16[3]) == std::pair{ENG, SVK});  // 40: 1C–3E
    REQUIRE(pairOf(r16[4]) == std::pair{POR, SVN});  // 41: 1F–3C
    REQUIRE(pairOf(r16[5]) == std::pair{FRA, BEL});  // 42: 2D–2E
    REQUIRE(pairOf(r16[6]) == std::pair{ROU, NED});  // 43: 1E–3D
    REQUIRE(pairOf(r16[7]) == std::pair{AUT, TUR});  // 44: 1D–2F
    for (std::size_t i = 0; i < r16.size(); ++i) {
        REQUIRE(r16[i].matchNumber == 37 + static_cast<int>(i));
        REQUIRE(r16[i].stage == core::Stage::RoundOf16);
    }
}

TEST_CASE("Round of 16 uses the third-place combination of the qualified groups",
          "[tournament][bracket]") {
    const auto teams = makeTestTeams();
    // Thirds from A, B, C, D qualify -> ABCD: 1B–3A, 1C–3D, 1E–3B, 1F–3C.
    const std::array<core::TeamId, 4> thirds{HUN, CRO, SVN, NED};
    const auto r16 = tournament::roundOf16Fixtures(standings2024(), thirds, teams);
    REQUIRE(pairOf(r16[2]) == std::pair{ESP, HUN});  // 39: 1B–3A
    REQUIRE(pairOf(r16[3]) == std::pair{ENG, NED});  // 40: 1C–3D
    REQUIRE(pairOf(r16[4]) == std::pair{POR, SVN});  // 41: 1F–3C
    REQUIRE(pairOf(r16[6]) == std::pair{ROU, CRO});  // 43: 1E–3B
}

TEST_CASE("Feeder fixture takes winners of both feeder matches", "[tournament][bracket]") {
    const auto f = tournament::feederFixture(tournament::kQuarterFinals[0], {{39, ESP}, {37, GER}});
    REQUIRE(f.matchNumber == 45);
    REQUIRE(f.stage == core::Stage::QuarterFinal);
    REQUIRE(f.teamA == ESP);
    REQUIRE(f.teamB == GER);

    const auto final = tournament::feederFixture(tournament::kFinal, {{49, ESP}, {50, ENG}});
    REQUIRE(final.stage == core::Stage::Final);
    REQUIRE(pairOf(final) == std::pair{ESP, ENG});
}

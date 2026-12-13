#include "eurosim/core/rng.hpp"
#include "eurosim/core/types.hpp"
#include "eurosim/montecarlo/stats.hpp"
#include "eurosim/testing/fake_tournament.hpp"
#include "eurosim/testing/test_teams.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cstdint>

using namespace eurosim;

TEST_CASE("Estimate gives proportion and 95% interval", "[montecarlo][stats]") {
    const auto e = montecarlo::estimate(50, 100);
    REQUIRE(e.p == 0.5);
    REQUIRE_THAT(e.ciLow, Catch::Matchers::WithinAbs(0.402, 1e-12));
    REQUIRE_THAT(e.ciHigh, Catch::Matchers::WithinAbs(0.598, 1e-12));
    REQUIRE(montecarlo::estimate(0, 100).ciLow == 0.0);
    REQUIRE(montecarlo::estimate(100, 100).ciHigh == 1.0);
}

TEST_CASE("Recording one outcome produces consistent counts", "[montecarlo][stats]") {
    const testing::FakeTournament t(testing::makeTestTeams());
    core::Rng rng(3);
    const auto o = t.run({}, rng);
    montecarlo::Stats s;
    s.record(o);
    REQUIRE(s.runs() == 1);
    std::int64_t champions = 0;
    std::int64_t inR16 = 0;
    std::int64_t firstPlaces = 0;
    std::int64_t thirds = 0;
    for (core::TeamId id = 0; id < core::kTeamCount; ++id) {
        champions += s.championCount(id);
        inR16 += s.reachedCount(id, core::Stage::RoundOf16);
        firstPlaces += s.groupPositionCount(id, 1);
        thirds += s.advancedAsThirdCount(id);
        REQUIRE(s.reachedCount(id, core::Stage::Group) == 1);
    }
    REQUIRE(champions == 1);
    REQUIRE(inR16 == 16);
    REQUIRE(firstPlaces == 6);
    REQUIRE(thirds == 4);
    REQUIRE(s.championCount(o.champion) == 1);
    REQUIRE(s.reachedCount(o.champion, core::Stage::Final) == 1);
    REQUIRE(s.finals().size() == 1);
    REQUIRE(s.finals().begin()->second == 1);
}

TEST_CASE("Merging equals recording everything in one Stats", "[montecarlo][stats]") {
    const testing::FakeTournament t(testing::makeTestTeams());
    core::Rng rng(5);
    const auto o1 = t.run({}, rng);
    const auto o2 = t.run({}, rng);
    montecarlo::Stats a;
    montecarlo::Stats b;
    montecarlo::Stats c;
    a.record(o1);
    b.record(o2);
    c.record(o1);
    c.record(o2);
    a.merge(b);
    REQUIRE(a == c);
    REQUIRE(a.runs() == 2);
}

TEST_CASE("Round of 16 opponents are counted both ways", "[montecarlo][stats]") {
    const testing::FakeTournament t(testing::makeTestTeams());
    core::Rng rng(11);
    const auto o = t.run({}, rng);
    montecarlo::Stats s;
    s.record(o);
    for (const auto& m : o.matches) {
        if (m.stage != core::Stage::RoundOf16) {
            continue;
        }
        REQUIRE(s.roundOf16OpponentCount(m.teamA, m.teamB) == 1);
        REQUIRE(s.roundOf16OpponentCount(m.teamB, m.teamA) == 1);
        REQUIRE(s.roundOf16OpponentCount(m.teamA, m.teamA) == 0);
    }
}

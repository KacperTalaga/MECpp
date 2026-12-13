#include "eurosim/core/interfaces.hpp"
#include "eurosim/testing/fake_tournament.hpp"
#include "eurosim/testing/null_rating_updater.hpp"
#include "eurosim/testing/scripted_match_simulator.hpp"
#include "eurosim/testing/test_teams.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>

using namespace eurosim;

TEST_CASE("Test teams follow the id invariant", "[support]") {
    const auto teams = testing::makeTestTeams();
    REQUIRE(teams.size() == 24);
    for (std::size_t i = 0; i < teams.size(); ++i) {
        REQUIRE(teams[i].id == i);
        REQUIRE(core::groupIndex(teams[i].group) * 4 + teams[i].groupPosition - 1 ==
                static_cast<int>(i));
    }
    REQUIRE(teams[0].code == "GER");
    REQUIRE(teams[0].isHost);
    REQUIRE(teams[9].code == "DEN");
    REQUIRE(teams[23].code == "CZE");
}

TEST_CASE("Scripted simulator returns the scripted score", "[support]") {
    const auto teams = testing::makeTestTeams();
    const core::TeamState s{1500, 0};
    core::Rng rng(1);
    const testing::ScriptedMatchSimulator sim({{1, {5, 1}}});
    const auto r = sim.play({teams[0], teams[1], s, s, core::Stage::Group, false}, 1, rng);
    REQUIRE(r.goalsA == 5);
    REQUIRE(r.goalsB == 1);
    REQUIRE(r.teamA == 0);
    REQUIRE(r.teamB == 1);
}

TEST_CASE("Unscripted match is won 1-0 by the stronger team", "[support]") {
    const auto teams = testing::makeTestTeams();
    const core::TeamState weak{1500, 0};
    const core::TeamState strong{1500, 25};
    core::Rng rng(1);
    const testing::ScriptedMatchSimulator sim;
    const auto r = sim.play({teams[0], teams[1], weak, strong, core::Stage::Group, false}, 2, rng);
    REQUIRE(r.goalsA == 0);
    REQUIRE(r.goalsB == 1);
    REQUIRE(r.winner() == 1);
}

TEST_CASE("Unscripted knockout between equal teams goes to penalties", "[support]") {
    const auto teams = testing::makeTestTeams();
    const core::TeamState s{1500, 0};
    core::Rng rng(1);
    const testing::ScriptedMatchSimulator sim;
    const auto r = sim.play({teams[0], teams[1], s, s, core::Stage::RoundOf16, true}, 37, rng);
    REQUIRE(r.extraTime);
    REQUIRE(r.penalties.has_value());
    REQUIRE(r.winner() == 0);
}

TEST_CASE("Null rating updater keeps the initial Elo", "[support]") {
    const auto teams = testing::makeTestTeams();
    core::Rng rng(1);
    const testing::NullRatingUpdater updater;
    auto stateA = updater.initialState(teams[0], rng);
    auto stateB = updater.initialState(teams[1], rng);
    REQUIRE(stateA.currentElo == teams[0].elo);
    REQUIRE(stateA.formOffset == 0.0);
    const core::MatchResult result{.matchNumber = 1, .teamA = 0, .teamB = 1, .goalsA = 3};
    updater.update(result, teams[0], teams[1], stateA, stateB);
    REQUIRE(stateA.currentElo == teams[0].elo);
    REQUIRE(stateB.currentElo == teams[1].elo);
}

TEST_CASE("Fake tournament outcome is structurally valid", "[support]") {
    const testing::FakeTournament t(testing::makeTestTeams());
    core::Rng rng(9);
    const auto o = t.run({}, rng);
    int inR16 = 0;
    for (const auto stage : o.reached) {
        if (stage != core::Stage::Group) {
            ++inR16;
        }
    }
    REQUIRE(inR16 == 16);
    REQUIRE(o.reached[o.champion] == core::Stage::Final);
    REQUIRE(o.matches.size() == 15);
    REQUIRE(o.matches.back().matchNumber == 51);
}

TEST_CASE("Fake tournament is deterministic for a seed", "[support][determinism]") {
    const testing::FakeTournament t(testing::makeTestTeams());
    core::Rng rngA(9);
    core::Rng rngB(9);
    const auto a = t.run({}, rngA);
    const auto b = t.run({}, rngB);
    REQUIRE(a.groupStandings == b.groupStandings);
    REQUIRE(a.champion == b.champion);
}

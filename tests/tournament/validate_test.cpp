#include "eurosim/core/input_error.hpp"
#include "eurosim/testing/null_rating_updater.hpp"
#include "eurosim/testing/scripted_match_simulator.hpp"
#include "eurosim/testing/test_teams.hpp"
#include "eurosim/tournament/euro24_tournament.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <vector>

#include "tournament_test_helpers.hpp"

namespace core = eurosim::core;
namespace testing = eurosim::testing;
using Catch::Matchers::ContainsSubstring;
using eurosim::tournament::Euro24Tournament;
using namespace eurosim::tournament_test;

namespace {

core::MatchResult result(int matchNumber, core::TeamId teamA, core::TeamId teamB, int goalsA,
                         int goalsB) {
    return core::MatchResult{.matchNumber = matchNumber,
                             .stage = core::stageOfMatch(matchNumber),
                             .teamA = teamA,
                             .teamB = teamB,
                             .goalsA = goalsA,
                             .goalsB = goalsB};
}

/// Adds group `group` with all matches won 1–0 by the team with the lower draw position,
/// so the group ends in draw order.
void addGroupInDrawOrder(core::FixedResults& fixed, int group) {
    for (const auto& f : eurosim::tournament::kGroupFixtures) {
        if (f.group != group) {
            continue;
        }
        const bool firstListedWins = f.positionA < f.positionB;
        fixed.byMatchNumber[f.matchNumber] =
            result(f.matchNumber, teamAt(group, f.positionA), teamAt(group, f.positionB),
                   firstListedWins ? 1 : 0, firstListedWins ? 0 : 1);
    }
}

/// All 36 group matches in draw order. Thirds then qualify from A, B, C, D (higher Elo),
/// so the round of 16 is: 37 GER–DEN, 38 SCO–CRO, 39 ESP–HUN, 40 SVN–AUT, 41 TUR–SRB,
/// 42 NED–SVK, 43 BEL–ITA, 44 POL–GEO.
core::FixedResults allGroups() {
    core::FixedResults fixed;
    for (int g = 0; g < 6; ++g) {
        addGroupInDrawOrder(fixed, g);
    }
    return fixed;
}

/// Round of 16 above, won by the first listed team.
void addRoundOf16(core::FixedResults& fixed) {
    const std::vector<std::pair<core::TeamId, core::TeamId>> pairs{
        {GER, DEN}, {SCO, CRO}, {ESP, HUN}, {SVN, AUT},
        {TUR, SRB}, {NED, SVK}, {BEL, ITA}, {POL, GEO}};
    int matchNumber = 37;
    for (const auto& [a, b] : pairs) {
        fixed.byMatchNumber[matchNumber] = result(matchNumber, a, b, 2, 0);
        ++matchNumber;
    }
}

struct Fixture {
    std::vector<core::Team> teams = testing::makeTestTeams();
    testing::ScriptedMatchSimulator simulator;
    testing::NullRatingUpdater updater;
    Euro24Tournament tournament{teams, simulator, updater};
};

}  // namespace

TEST_CASE("Empty and group-only scenarios are valid", "[tournament][validate]") {
    const Fixture f;
    REQUIRE_NOTHROW(f.tournament.validate({}));

    core::FixedResults some;
    some.byMatchNumber[1] = result(1, GER, SCO, 5, 1);
    some.byMatchNumber[30] = result(30, DEN, SRB, 0, 0);
    REQUIRE_NOTHROW(f.tournament.validate(some));
    REQUIRE_NOTHROW(f.tournament.validate(allGroups()));
}

TEST_CASE("Group result with wrong pairing is rejected", "[tournament][validate]") {
    const Fixture f;
    core::FixedResults fixed;
    fixed.byMatchNumber[1] = result(1, GER, HUN, 1, 0);
    REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 1:"));
    REQUIRE_THROWS_AS(f.tournament.validate(fixed), core::InputError);
}

TEST_CASE("Reversed orientation of a group result is accepted", "[tournament][validate]") {
    const Fixture f;
    core::FixedResults fixed;
    fixed.byMatchNumber[1] = result(1, SCO, GER, 1, 5);
    REQUIRE_NOTHROW(f.tournament.validate(fixed));
}

TEST_CASE("Group result with penalties is rejected", "[tournament][validate]") {
    const Fixture f;
    core::FixedResults fixed;
    auto r = result(1, GER, SCO, 1, 1);
    r.penalties = core::PenaltyShootout{.goalsA = 5, .goalsB = 4};
    fixed.byMatchNumber[1] = r;
    REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 1:"));
}

TEST_CASE("Knockout result without its dependencies is rejected", "[tournament][validate]") {
    const Fixture f;

    SECTION("quarter-final without its round-of-16 matches") {
        core::FixedResults fixed;
        fixed.byMatchNumber[45] = result(45, ESP, GER, 2, 1);
        REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 45:"));
    }
    SECTION("match 37 with only group A fixed") {
        core::FixedResults fixed;
        addGroupInDrawOrder(fixed, 0);
        fixed.byMatchNumber[37] = result(37, GER, DEN, 2, 0);
        REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 37:"));
    }
    SECTION("match 39 (third-placed opponent) with only groups B, A, D, E, F fixed") {
        core::FixedResults fixed;
        for (const int g : {0, 1, 3, 4, 5}) {
            addGroupInDrawOrder(fixed, g);
        }
        fixed.byMatchNumber[39] = result(39, ESP, HUN, 2, 0);
        REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 39:"));
    }
    SECTION("group incomplete by one match") {
        core::FixedResults fixed = allGroups();
        fixed.byMatchNumber.erase(36);
        fixed.byMatchNumber[39] = result(39, ESP, HUN, 2, 0);
        REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 39:"));
    }
}

TEST_CASE("Knockout result with wrong pairing is rejected", "[tournament][validate]") {
    const Fixture f;
    auto fixed = allGroups();
    addRoundOf16(fixed);
    REQUIRE_NOTHROW(f.tournament.validate(fixed));

    // 45 = W39–W37 = ESP–GER. FRA did not even reach the round of 16.
    fixed.byMatchNumber[45] = result(45, ESP, FRA, 1, 0);
    REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 45:"));

    fixed.byMatchNumber[45] = result(45, GER, ESP, 0, 1);  // correct pair, reversed
    REQUIRE_NOTHROW(f.tournament.validate(fixed));
}

TEST_CASE("Round of 16 pairing with a wrong third-placed team is rejected",
          "[tournament][validate]") {
    const Fixture f;
    auto fixed = allGroups();
    fixed.byMatchNumber[39] = result(39, ESP, ITA, 1, 0);  // ITA is 3B; 1B plays 3A (HUN)
    REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 39:"));
}

TEST_CASE("Match 37 needs only groups A and C", "[tournament][validate]") {
    const Fixture f;
    core::FixedResults fixed;
    addGroupInDrawOrder(fixed, 0);
    addGroupInDrawOrder(fixed, 2);
    fixed.byMatchNumber[37] = result(37, GER, DEN, 2, 0);
    REQUIRE_NOTHROW(f.tournament.validate(fixed));

    fixed.byMatchNumber[37] = result(37, GER, SRB, 2, 0);  // SRB is 3rd in C
    REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 37:"));
}

TEST_CASE("Drawn knockout result needs a decisive shoot-out", "[tournament][validate]") {
    const Fixture f;
    auto fixed = allGroups();
    auto r = result(37, GER, DEN, 1, 1);
    r.extraTime = true;
    fixed.byMatchNumber[37] = r;
    REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 37:"));

    r.penalties = core::PenaltyShootout{.goalsA = 3, .goalsB = 3};
    fixed.byMatchNumber[37] = r;
    REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 37:"));

    r.penalties = core::PenaltyShootout{.goalsA = 4, .goalsB = 3};
    fixed.byMatchNumber[37] = r;
    REQUIRE_NOTHROW(f.tournament.validate(fixed));
}

TEST_CASE("Complete scenario is valid and fully determines the run", "[tournament][validate]") {
    const Fixture f;
    auto fixed = allGroups();
    addRoundOf16(fixed);
    // QF: 45 ESP–GER, 46 TUR–NED, 47 BEL–POL, 48 SVN–SCO; SF: 49 ESP–TUR, 50 BEL–SVN; F ESP–BEL.
    fixed.byMatchNumber[45] = result(45, ESP, GER, 1, 0);
    fixed.byMatchNumber[46] = result(46, TUR, NED, 1, 0);
    fixed.byMatchNumber[47] = result(47, BEL, POL, 1, 0);
    fixed.byMatchNumber[48] = result(48, SVN, SCO, 1, 0);
    fixed.byMatchNumber[49] = result(49, ESP, TUR, 1, 0);
    fixed.byMatchNumber[50] = result(50, SVN, BEL, 0, 1);
    fixed.byMatchNumber[51] = result(51, BEL, ESP, 0, 1);
    REQUIRE_NOTHROW(f.tournament.validate(fixed));

    core::Rng rng(1);
    const auto outcome = f.tournament.run(fixed, rng);
    REQUIRE(outcome.champion == ESP);
    REQUIRE(outcome.matches[50].teamA == ESP);  // normalised to W49–W50
}

TEST_CASE("Match number outside 1-51 is rejected", "[tournament][validate]") {
    const Fixture f;
    core::FixedResults fixed;
    fixed.byMatchNumber[52] = result(51, ESP, ENG, 2, 1);
    fixed.byMatchNumber[52].matchNumber = 52;
    REQUIRE_THROWS_WITH(f.tournament.validate(fixed), ContainsSubstring("match 52:"));
}

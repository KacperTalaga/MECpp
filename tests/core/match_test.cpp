#include "eurosim/core/match.hpp"
#include "eurosim/core/types.hpp"

#include <catch2/catch_test_macros.hpp>

using eurosim::core::groupIndex;
using eurosim::core::groupLetter;
using eurosim::core::MatchResult;
using eurosim::core::PenaltyShootout;
using eurosim::core::Stage;
using eurosim::core::stageOfMatch;

TEST_CASE("Winner of a decided match is the team with more goals", "[core]") {
    const MatchResult r{.matchNumber = 37,
                        .stage = Stage::RoundOf16,
                        .teamA = 3,
                        .teamB = 9,
                        .goalsA = 0,
                        .goalsB = 2};
    REQUIRE(r.winner() == 9);
}

TEST_CASE("Winner after a penalty shoot-out is decided by penalties", "[core]") {
    const MatchResult r{.matchNumber = 45,
                        .stage = Stage::QuarterFinal,
                        .teamA = 4,
                        .teamB = 12,
                        .goalsA = 1,
                        .goalsB = 1,
                        .extraTime = true,
                        .penalties = PenaltyShootout{3, 5}};
    REQUIRE(r.isDraw());
    REQUIRE(r.winner() == 12);
}

TEST_CASE("Stage is derived from the UEFA match number", "[core]") {
    REQUIRE(stageOfMatch(1) == Stage::Group);
    REQUIRE(stageOfMatch(36) == Stage::Group);
    REQUIRE(stageOfMatch(37) == Stage::RoundOf16);
    REQUIRE(stageOfMatch(44) == Stage::RoundOf16);
    REQUIRE(stageOfMatch(45) == Stage::QuarterFinal);
    REQUIRE(stageOfMatch(48) == Stage::QuarterFinal);
    REQUIRE(stageOfMatch(49) == Stage::SemiFinal);
    REQUIRE(stageOfMatch(50) == Stage::SemiFinal);
    REQUIRE(stageOfMatch(51) == Stage::Final);
}

TEST_CASE("Group letters and indices map both ways", "[core]") {
    REQUIRE(groupIndex('A') == 0);
    REQUIRE(groupIndex('F') == 5);
    REQUIRE(groupLetter(0) == 'A');
    REQUIRE(groupLetter(5) == 'F');
}

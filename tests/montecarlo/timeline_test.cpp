#include "eurosim/core/match.hpp"
#include "eurosim/montecarlo/runner.hpp"
#include "eurosim/montecarlo/timeline.hpp"
#include "eurosim/testing/fake_tournament.hpp"
#include "eurosim/testing/test_teams.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

using namespace eurosim;

namespace {

core::MatchResult dummyResult(int matchNumber) {
    return {.matchNumber = matchNumber,
            .stage = core::stageOfMatch(matchNumber),
            .teamA = 0,
            .teamB = 1,
            .goalsA = 1,
            .goalsB = 0};
}

core::FixedResults fixedRange(int first, int last) {
    core::FixedResults fixed;
    for (int n = first; n <= last; ++n) {
        fixed.byMatchNumber.emplace(n, dummyResult(n));
    }
    return fixed;
}

std::vector<std::string> labels(const std::vector<montecarlo::Checkpoint>& checkpoints) {
    std::vector<std::string> result;
    for (const auto& checkpoint : checkpoints) {
        result.push_back(checkpoint.label);
    }
    return result;
}

}  // namespace

TEST_CASE("Checkpoints stop at the first incomplete matchday", "[montecarlo][timeline]") {
    using montecarlo::timelineCheckpoints;
    REQUIRE(labels(timelineCheckpoints(fixedRange(1, 24))) ==
            std::vector<std::string>{"start", "MD1", "MD2"});
    REQUIRE(labels(timelineCheckpoints(fixedRange(1, 51))).size() == 7);

    auto gap = fixedRange(1, 12);
    gap.byMatchNumber.emplace(30, dummyResult(30));
    REQUIRE(labels(timelineCheckpoints(gap)) == std::vector<std::string>{"start", "MD1"});

    REQUIRE(labels(timelineCheckpoints({})) == std::vector<std::string>{"start"});
}

TEST_CASE("resultsUpTo keeps only matches up to the cutoff", "[montecarlo][timeline]") {
    const auto upTo36 = montecarlo::resultsUpTo(fixedRange(1, 51), 36);
    REQUIRE(upTo36.byMatchNumber.size() == 36);
    REQUIRE(upTo36.byMatchNumber.rbegin()->first == 36);
    REQUIRE(montecarlo::resultsUpTo(fixedRange(1, 51), 0).byMatchNumber.empty());
}

TEST_CASE("Timeline runs one simulation per checkpoint", "[montecarlo][timeline]") {
    const testing::FakeTournament t(testing::makeTestTeams());
    const montecarlo::Runner runner(t, {.runs = 1000, .threads = 2, .seed = 4});
    const auto all = fixedRange(1, 24);
    const auto points = montecarlo::runTimeline(runner, all);
    REQUIRE(points.size() == montecarlo::timelineCheckpoints(all).size());
    for (const auto& point : points) {
        REQUIRE(point.stats.runs() == 1000);
    }
    REQUIRE(points.back().checkpoint.lastMatchNumber == 24);
}

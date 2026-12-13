#include "eurosim/core/rng.hpp"
#include "eurosim/montecarlo/runner.hpp"
#include "eurosim/report/console_report.hpp"
#include "eurosim/testing/fake_tournament.hpp"
#include "eurosim/testing/test_teams.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace eurosim;

namespace {

montecarlo::Stats makeStats(const std::vector<core::Team>& teams) {
    const testing::FakeTournament t(teams);
    return montecarlo::Runner(t, {.runs = 2000, .threads = 2, .seed = 21}).run({});
}

// Team ids ordered by the first position of their code in text; teams that do not appear are left
// out.
std::vector<core::TeamId> codesInOrderOfAppearance(const std::string& text,
                                                   const std::vector<core::Team>& teams) {
    std::vector<std::pair<std::size_t, core::TeamId>> found;
    for (const auto& team : teams) {
        if (const auto pos = text.find(team.code); pos != std::string::npos) {
            found.emplace_back(pos, team.id);
        }
    }
    std::ranges::sort(found);
    std::vector<core::TeamId> ids;
    for (const auto& [pos, id] : found) {
        ids.push_back(id);
    }
    return ids;
}

int countLinesContaining(const std::string& text, const std::string& needle) {
    std::istringstream lines(text);
    int count = 0;
    for (std::string line; std::getline(lines, line);) {
        if (line.find(needle) != std::string::npos) {
            ++count;
        }
    }
    return count;
}

}  // namespace

TEST_CASE("Summary lists all teams sorted by title chance", "[report]") {
    const auto teams = testing::makeTestTeams();
    const auto stats = makeStats(teams);
    std::ostringstream out;
    report::printSummary(out, stats, teams);
    const auto ids = codesInOrderOfAppearance(out.str(), teams);
    REQUIRE(ids.size() == 24);
    REQUIRE(std::ranges::is_sorted(ids, std::greater{},
                                   [&](core::TeamId id) { return stats.championCount(id); }));
}

TEST_CASE("Group tables list every team once per group", "[report]") {
    const auto teams = testing::makeTestTeams();
    const auto stats = makeStats(teams);
    std::ostringstream out;
    report::printGroups(out, stats, teams);
    REQUIRE(codesInOrderOfAppearance(out.str(), teams).size() == 24);
    REQUIRE(countLinesContaining(out.str(), "Group ") == 6);
}

TEST_CASE("Top finals show at most the requested number of pairs", "[report]") {
    const auto teams = testing::makeTestTeams();
    const auto stats = makeStats(teams);
    std::ostringstream out;
    report::printTopFinals(out, stats, teams, 3);
    REQUIRE(countLinesContaining(out.str(), " - ") == 3);
}

TEST_CASE("Round of 16 opponents list the most frequent rivals", "[report]") {
    const auto teams = testing::makeTestTeams();
    const auto stats = makeStats(teams);
    std::ostringstream out;
    report::printRoundOf16Opponents(out, stats, teams, 12, 4);
    const std::string text = out.str();
    REQUIRE(text.find("POL") != std::string::npos);
    REQUIRE(countLinesContaining(text, "%") <= 4);
    REQUIRE(countLinesContaining(text, "%") >= 1);
}

TEST_CASE("Single tournament printout contains every played match", "[report]") {
    const auto teams = testing::makeTestTeams();
    const testing::FakeTournament t(teams);
    core::Rng rng(8);
    const auto outcome = t.run({}, rng);
    std::ostringstream out;
    report::printSingleTournament(out, outcome, teams);
    const std::string text = out.str();
    for (const auto& match : outcome.matches) {
        REQUIRE(text.find("M" + std::to_string(match.matchNumber) + " ") != std::string::npos);
    }
    REQUIRE(text.find("Champion: " + teams[outcome.champion].code) != std::string::npos);
}

#include "eurosim/core/input_error.hpp"
#include "eurosim/io/results_reader.hpp"
#include "eurosim/io/teams_reader.hpp"
#include "eurosim/testing/test_teams.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <sstream>
#include <string>

namespace {

using namespace eurosim;

const std::string kHeader = "match,teamA,teamB,goalsA,goalsB,extra_time,pen_a,pen_b\n";

std::map<std::string, core::TeamId> testIndex() {
    return io::indexByCode(testing::makeTestTeams());
}

}  // namespace

TEST_CASE("Group and knockout results are parsed", "[io]") {
    std::istringstream in(kHeader + "1,GER,SCO,5,1,0,,\n"
                                    "45,ESP,GER,2,1,1,,\n"
                                    "46,POR,FRA,0,0,1,3,5\n");
    const auto index = testIndex();
    const auto fixed = io::parseResults(in, "r.csv", index);
    REQUIRE(fixed.byMatchNumber.size() == 3);

    const auto& opener = fixed.byMatchNumber.at(1);
    REQUIRE(opener.stage == core::Stage::Group);
    REQUIRE(opener.teamA == index.at("GER"));
    REQUIRE(opener.teamB == index.at("SCO"));
    REQUIRE(opener.goalsA == 5);
    REQUIRE(opener.goalsB == 1);
    REQUIRE_FALSE(opener.extraTime);
    REQUIRE_FALSE(opener.penalties);

    REQUIRE(fixed.byMatchNumber.at(45).stage == core::Stage::QuarterFinal);
    REQUIRE(fixed.byMatchNumber.at(45).extraTime);
    REQUIRE(fixed.byMatchNumber.at(46).penalties.has_value());
    REQUIRE(fixed.byMatchNumber.at(46).winner() == index.at("FRA"));
}

TEST_CASE("Empty scenario file yields no fixed results", "[io]") {
    std::istringstream in(kHeader + "\r\n");
    REQUIRE(io::parseResults(in, "r.csv", testIndex()).byMatchNumber.empty());
}

TEST_CASE("Invalid result rows report file and line", "[io]") {
    auto [row, fragment] = GENERATE(table<std::string, std::string>({
        {"52,GER,SCO,1,0,0,,", "match"},
        {"0,GER,SCO,1,0,0,,", "match"},
        {"1,GER,XXX,1,0,0,,", "unknown team"},
        {"1,GER,GER,1,0,0,,", "same team"},
        {"1,GER,SCO,-1,0,0,,", "goals"},
        {"1,GER,SCO,x,0,0,,", "goals"},
        {"1,GER,SCO,1,0,2,,", "extra_time"},
        {"1,GER,SCO,1,1,1,,", "group"},
        {"1,GER,SCO,1,1,0,4,3", "group"},
        {"37,GER,DEN,1,1,0,,", "draw"},
        {"37,GER,DEN,1,1,1,,", "draw"},
        {"37,GER,DEN,1,1,1,4,4", "penalties"},
        {"37,GER,DEN,2,1,1,4,3", "penalties"},
        {"37,GER,DEN,1,1,1,4,", "penalties"},
        {"37,GER,DEN,1,0,0", "columns"},
    }));
    std::istringstream in(kHeader + row + "\n");
    REQUIRE_THROWS_WITH(io::parseResults(in, "r.csv", testIndex()),
                        Catch::Matchers::StartsWith("r.csv:2:") &&
                            Catch::Matchers::ContainsSubstring(fragment));
}

TEST_CASE("Duplicate match number is rejected", "[io]") {
    std::istringstream in(kHeader + "1,GER,SCO,1,0,0,,\n1,GER,SCO,2,0,0,,\n");
    REQUIRE_THROWS_WITH(io::parseResults(in, "r.csv", testIndex()),
                        Catch::Matchers::StartsWith("r.csv:3:") &&
                            Catch::Matchers::ContainsSubstring("duplicate match"));
}

TEST_CASE("Invalid results header is rejected", "[io]") {
    std::istringstream in("match,a,b\n1,GER,SCO,1,0,0,,\n");
    REQUIRE_THROWS_WITH(io::parseResults(in, "r.csv", testIndex()),
                        Catch::Matchers::StartsWith("r.csv:1:"));
}

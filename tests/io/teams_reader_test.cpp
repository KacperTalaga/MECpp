#include "eurosim/core/input_error.hpp"
#include "eurosim/io/teams_reader.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <array>
#include <cstddef>
#include <sstream>
#include <string>
#include <string_view>

namespace {

using namespace eurosim;

// Rows in group-draw order (A1 … F4); written to the file in a shuffled order.
inline constexpr std::array<std::string_view, 24> kRows{
    "GER,Germany,A,1,1990,1,40,0",  "SCO,Scotland,A,2,1780,0,40,0",
    "HUN,Hungary,A,3,1800,0,40,0",  "SUI,Switzerland,A,4,1850,0,40,0",
    "ESP,Spain,B,1,2030,0,40,0",    "CRO,Croatia,B,2,1890,0,40,0",
    "ITA,Italy,B,3,1900,0,40,0",    "ALB,Albania,B,4,1650,0,40,0",
    "SVN,Slovenia,C,1,1700,0,40,0", "DEN,Denmark,C,2,1870,0,40,0",
    "SRB,Serbia,C,3,1790,0,40,0",   "ENG,England,C,4,2040,0,40,0",
    "POL,Poland,D,1,1780,0,40,0",   "NED,Netherlands,D,2,1980,0,40,0",
    "AUT,Austria,D,3,1880,0,40,0",  "FRA,France,D,4,2070,0,40,0",
    "BEL,Belgium,E,1,1990,0,40,0",  "SVK,Slovakia,E,2,1700,0,40,0",
    "ROU,Romania,E,3,1720,0,40,0",  "UKR,Ukraine,E,4,1800,0,40,0",
    "TUR,Turkey,F,1,1780,0,40,0",   "GEO,Georgia,F,2,1600,0,40,0",
    "POR,Portugal,F,3,2010,0,40,0", "CZE,Czech Republic,F,4,1760,0,40,0",
};

inline constexpr std::string_view kHeader =
    "code,name,group,position,elo,host,volatility,penalty_skill";

std::string validTeamsCsv() {
    std::string csv = std::string(kHeader) + "\n";
    // Groups F … A, positions in draw order: the parser must sort the rows itself.
    for (int group = 5; group >= 0; --group) {
        for (int pos = 0; pos < 4; ++pos) {
            csv += std::string(kRows[static_cast<std::size_t>(group * 4 + pos)]) + "\n";
        }
    }
    return csv;
}

std::string replaceLine(const std::string& text, int lineNumber, const std::string& replacement) {
    std::istringstream in(text);
    std::string out;
    std::string line;
    for (int n = 1; std::getline(in, line); ++n) {
        out += (n == lineNumber ? replacement : line) + "\n";
    }
    return out;
}

std::string lineOf(const std::string& text, int lineNumber) {
    std::istringstream in(text);
    std::string line;
    for (int n = 1; std::getline(in, line); ++n) {
        if (n == lineNumber) {
            return line;
        }
    }
    return {};
}

std::string firstLines(const std::string& text, int count) {
    std::istringstream in(text);
    std::string out;
    std::string line;
    for (int n = 1; n <= count && std::getline(in, line); ++n) {
        out += line + "\n";
    }
    return out;
}

}  // namespace

TEST_CASE("Valid teams file is parsed and ordered by group and position", "[io]") {
    std::istringstream in(validTeamsCsv());
    const auto teams = io::parseTeams(in, "teams.csv");
    REQUIRE(teams.size() == 24);
    for (std::size_t i = 0; i < 24; ++i) {
        REQUIRE(teams[i].id == i);
        REQUIRE(static_cast<std::size_t>(core::groupIndex(teams[i].group) * 4 +
                                         teams[i].groupPosition - 1) == i);
    }
    REQUIRE(teams[0].code == "GER");
    REQUIRE(teams[0].name == "Germany");
    REQUIRE(teams[0].isHost);
    REQUIRE(teams[0].elo == 1990.0);
    REQUIRE(teams[0].volatility == 40.0);
    REQUIRE_FALSE(teams[1].isHost);
    REQUIRE(teams[23].code == "CZE");
    REQUIRE(teams[23].name == "Czech Republic");
}

TEST_CASE("Index by code maps every code to its id", "[io]") {
    std::istringstream in(validTeamsCsv());
    const auto index = io::indexByCode(io::parseTeams(in, "teams.csv"));
    REQUIRE(index.size() == 24);
    REQUIRE(index.at("GER") == 0);
    REQUIRE(index.at("POL") == 12);
    REQUIRE(index.at("CZE") == 23);
}

TEST_CASE("CRLF line endings and UTF-8 BOM are accepted", "[io]") {
    const auto teams = io::readTeams(EUROSIM_TEST_DATA_DIR "/teams_crlf_bom.csv");
    REQUIRE(teams.size() == 24);
    REQUIRE(teams[0].code == "GER");
    REQUIRE(teams[23].name == "Czech Republic");
}

TEST_CASE("Trailing blank lines are ignored", "[io]") {
    std::istringstream in(validTeamsCsv() + "\n\n   \n");
    REQUIRE(io::parseTeams(in, "teams.csv").size() == 24);
}

TEST_CASE("Invalid team rows report file and line", "[io]") {
    // Each case replaces line 5 of the valid file.
    auto [row, fragment] = GENERATE(table<std::string, std::string>({
        {"POL,Poland,X,1,1800,0,40,0", "group"},
        {"POL,Poland,D,5,1800,0,40,0", "position"},
        {"POL,Poland,D,1,abc,0,40,0", "elo"},
        {"POL,Poland,D,1,1800,2,40,0", "host"},
        {"POL,Poland,D,1,1800,0,-1,0", "volatility"},
        {"POL,Poland,D,1,1800,0,40,1.5", "penalty_skill"},
        {"POL,Poland,D,1,1800,0,40", "columns"},
    }));
    std::istringstream in(replaceLine(validTeamsCsv(), 5, row));
    REQUIRE_THROWS_WITH(io::parseTeams(in, "teams.csv"),
                        Catch::Matchers::StartsWith("teams.csv:5:") &&
                            Catch::Matchers::ContainsSubstring(fragment));
}

TEST_CASE("Invalid header is rejected", "[io]") {
    std::istringstream in(replaceLine(validTeamsCsv(), 1, "code,name,group"));
    REQUIRE_THROWS_WITH(io::parseTeams(in, "teams.csv"),
                        Catch::Matchers::StartsWith("teams.csv:1:") &&
                            Catch::Matchers::ContainsSubstring("header"));
}

TEST_CASE("Duplicate code and wrong team count are rejected", "[io]") {
    const std::string csv = validTeamsCsv();
    std::istringstream dup(replaceLine(csv, 3, lineOf(csv, 2)));
    REQUIRE_THROWS_WITH(io::parseTeams(dup, "teams.csv"),
                        Catch::Matchers::StartsWith("teams.csv:3:") &&
                            Catch::Matchers::ContainsSubstring("duplicate"));

    // Same group position as line 2 (F1), different code.
    std::istringstream slot(replaceLine(csv, 3, "XXX,Nowhere,F,1,1500,0,40,0"));
    REQUIRE_THROWS_WITH(io::parseTeams(slot, "teams.csv"),
                        Catch::Matchers::StartsWith("teams.csv:3:") &&
                            Catch::Matchers::ContainsSubstring("duplicate group position"));

    std::istringstream few(firstLines(csv, 10));
    REQUIRE_THROWS_WITH(io::parseTeams(few, "teams.csv"),
                        Catch::Matchers::ContainsSubstring("expected 24 teams, got 9"));
}

TEST_CASE("Missing teams file is reported", "[io]") {
    REQUIRE_THROWS_AS(io::readTeams("no_such_file.csv"), core::InputError);
}

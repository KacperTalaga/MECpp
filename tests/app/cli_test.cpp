#include <CLI/CLI.hpp>
#include <catch2/catch_test_macros.hpp>

#include <filesystem>

#include "cli.hpp"

using namespace eurosim;

namespace {

app::CliOptions parse(const std::string& arguments) {
    CLI::App cli;
    app::CliOptions options;
    app::configureCli(cli, options);
    cli.parse(arguments, false);
    return options;
}

}  // namespace

TEST_CASE("CLI parses all options", "[app]") {
    const auto o = parse("--teams t.csv --runs 500 --threads 2 --seed 9 --model quarter "
                         "--config m.ini --results r.csv --timeline --static-elo --team POL "
                         "--out o --single --verbose");
    REQUIRE(o.teamsPath == std::filesystem::path("t.csv"));
    REQUIRE(o.runs == 500);
    REQUIRE(o.threads == 2);
    REQUIRE(o.seed == 9u);
    REQUIRE(o.model == "quarter");
    REQUIRE(o.configPath == std::filesystem::path("m.ini"));
    REQUIRE(o.resultsPath == std::filesystem::path("r.csv"));
    REQUIRE(o.timeline);
    REQUIRE(o.staticElo);
    REQUIRE(o.team == "POL");
    REQUIRE(o.outDir == std::filesystem::path("o"));
    REQUIRE(o.single);
    REQUIRE(o.verbose);
}

TEST_CASE("CLI defaults match the specification", "[app]") {
    const auto o = parse("--teams t.csv");
    REQUIRE(o.runs == 100000);
    REQUIRE(o.threads == 0);
    REQUIRE_FALSE(o.seed.has_value());
    REQUIRE(o.model == "poisson");
    REQUIRE_FALSE(o.configPath.has_value());
    REQUIRE_FALSE(o.resultsPath.has_value());
    REQUIRE_FALSE(o.outDir.has_value());
    REQUIRE_FALSE(o.team.has_value());
    REQUIRE_FALSE(o.timeline);
    REQUIRE_FALSE(o.staticElo);
    REQUIRE_FALSE(o.single);
    REQUIRE_FALSE(o.verbose);
}

TEST_CASE("CLI rejects bad values", "[app]") {
    REQUIRE_THROWS_AS(parse("--teams t.csv --model elo"), CLI::ParseError);
    REQUIRE_THROWS_AS(parse("--teams t.csv --runs 0"), CLI::ParseError);
    REQUIRE_THROWS_AS(parse("--teams t.csv --threads -1"), CLI::ParseError);
    REQUIRE_THROWS_AS(parse("--runs 10"), CLI::ParseError);
}

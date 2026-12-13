#include "eurosim/montecarlo/runner.hpp"
#include "eurosim/report/json_report.hpp"
#include "eurosim/testing/fake_tournament.hpp"
#include "eurosim/testing/test_teams.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <nlohmann/json.hpp>

#include <cstdint>
#include <filesystem>
#include <fstream>

using namespace eurosim;
namespace fs = std::filesystem;

TEST_CASE("JSON report contains teams, finals and metadata", "[report][json]") {
    const auto teams = testing::makeTestTeams();
    const testing::FakeTournament t(teams);
    const auto stats = montecarlo::Runner(t, {.runs = 2000, .threads = 2, .seed = 17}).run({});
    const report::ReportMetadata metadata{.seed = 17,
                                          .runs = 2000,
                                          .threads = 2,
                                          .model = "poisson",
                                          .dynamicElo = true,
                                          .version = "test"};

    const fs::path dir = fs::temp_directory_path() / "eurosim-tests" / "json";
    fs::remove_all(dir);
    const fs::path file = dir / "out" / "report.json";  // directory does not exist yet
    report::writeJsonReport(file, stats, teams, metadata);

    std::ifstream in(file);
    const auto json = nlohmann::json::parse(in);

    REQUIRE(json.at("metadata").at("seed").get<std::uint64_t>() == 17);
    REQUIRE(json.at("metadata").at("runs").get<std::int64_t>() == 2000);
    REQUIRE(json.at("metadata").at("model") == "poisson");
    REQUIRE(json.at("metadata").at("dynamicElo") == true);

    const auto& jsonTeams = json.at("teams");
    REQUIRE(jsonTeams.size() == 24);
    REQUIRE(jsonTeams.at(0).at("code") == "GER");
    REQUIRE(jsonTeams.at(0).at("group") == "A");
    REQUIRE(jsonTeams.at(0).at("groupPositions").size() == 4);
    double championSum = 0.0;
    double firstPlaceSum = 0.0;
    for (const auto& team : jsonTeams) {
        championSum += team.at("stages").at("champion").get<double>();
        firstPlaceSum += team.at("groupPositions").at(0).get<double>();
    }
    REQUIRE_THAT(championSum, Catch::Matchers::WithinAbs(1.0, 1e-9));
    REQUIRE_THAT(firstPlaceSum, Catch::Matchers::WithinAbs(6.0, 1e-9));

    double finalsSum = 0.0;
    for (const auto& final : json.at("finals")) {
        finalsSum += final.at("probability").get<double>();
    }
    REQUIRE(json.at("finals").size() == stats.finals().size());
    REQUIRE_THAT(finalsSum, Catch::Matchers::WithinAbs(1.0, 1e-9));

    REQUIRE(json.at("roundOf16Opponents").contains("POL"));
}

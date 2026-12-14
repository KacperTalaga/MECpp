#include "eurosim/io/config_reader.hpp"
#include "eurosim/io/teams_reader.hpp"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>

using namespace eurosim;

TEST_CASE("Repository model config loads", "[io][data]") {
    const auto values = io::readConfig(EUROSIM_DATA_DIR "/model.ini");
    REQUIRE(values.at("beta") == "0.88");
    REQUIRE(values.at("quarter_beta") == "0.92");
}

TEST_CASE("Repository teams file loads", "[io][data]") {
    const std::filesystem::path path = EUROSIM_DATA_DIR "/teams_euro2024.csv";
    if (!std::filesystem::exists(path)) {
        SKIP("data/teams_euro2024.csv not filled in yet (task A9, step 1)");
    }
    const auto teams = io::readTeams(path);
    REQUIRE(teams.size() == 24);
    REQUIRE(teams[0].code == "GER");
    REQUIRE(teams[0].isHost);
}

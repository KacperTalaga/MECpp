#include "eurosim/core/input_error.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>

TEST_CASE("InputError formats file and line", "[core]") {
    const eurosim::core::InputError error("teams.csv", 7, "unknown group 'X'");
    REQUIRE(std::string(error.what()) == "teams.csv:7: unknown group 'X'");
    REQUIRE(error.file() == "teams.csv");
    REQUIRE(error.line() == 7);
}

TEST_CASE("InputError without line omits the line number", "[core]") {
    const eurosim::core::InputError error("results.csv", 0, "cannot open file");
    REQUIRE(std::string(error.what()) == "results.csv: cannot open file");
}

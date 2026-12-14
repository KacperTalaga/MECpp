#include "eurosim/core/input_error.hpp"
#include "eurosim/io/config_reader.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <sstream>

using namespace eurosim;

TEST_CASE("Config lines, comments and blanks are parsed", "[io]") {
    std::istringstream in("# model\nmu = 1.4\n\nbeta=0.9  # tuned\r\n   # indented comment\n");
    const auto v = io::parseConfig(in, "model.ini");
    REQUIRE(v.size() == 2);
    REQUIRE(v.at("mu") == "1.4");
    REQUIRE(v.at("beta") == "0.9");
}

TEST_CASE("Config line without '=' is rejected", "[io]") {
    std::istringstream in("mu 1.4\n");
    REQUIRE_THROWS_WITH(io::parseConfig(in, "model.ini"),
                        Catch::Matchers::StartsWith("model.ini:1:"));
}

TEST_CASE("Config with a repeated or empty key is rejected", "[io]") {
    std::istringstream dup("mu = 1\n\nmu = 2\n");
    REQUIRE_THROWS_WITH(io::parseConfig(dup, "model.ini"),
                        Catch::Matchers::StartsWith("model.ini:3:") &&
                            Catch::Matchers::ContainsSubstring("duplicate"));
    std::istringstream empty(" = 2\n");
    REQUIRE_THROWS_AS(io::parseConfig(empty, "model.ini"), core::InputError);
}

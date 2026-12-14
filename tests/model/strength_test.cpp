#include "eurosim/model/strength.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>

using namespace eurosim;

TEST_CASE("Effective Elo adds form and host bonus", "[model]") {
    const core::Team host{.id = 0, .code = "GER", .isHost = true};
    const core::Team away{.id = 1, .code = "SCO"};
    const model::ModelParams p;
    REQUIRE(model::effectiveElo(host, {1900.0, -15.0}, p) == 1985.0);
    REQUIRE(model::effectiveElo(away, {1800.0, 20.0}, p) == 1820.0);
}

TEST_CASE("Expected goals are symmetric and grow with Elo difference", "[model]") {
    const auto even = model::expectedGoals(0.0, 1.3, 0.88);
    REQUIRE(even.a == 1.3);
    REQUIRE(even.b == 1.3);
    const auto fav = model::expectedGoals(400.0, 1.3, 0.88);
    REQUIRE_THAT(fav.a, Catch::Matchers::WithinRel(1.3 * std::exp(0.88), 1e-12));
    REQUIRE_THAT(fav.a * fav.b, Catch::Matchers::WithinRel(1.3 * 1.3, 1e-12));
    const auto under = model::expectedGoals(-400.0, 1.3, 0.88);
    REQUIRE_THAT(under.a, Catch::Matchers::WithinRel(fav.b, 1e-12));
}

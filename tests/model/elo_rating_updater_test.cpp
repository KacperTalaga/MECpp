#include "eurosim/model/elo_rating_updater.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <optional>
#include <utility>

using namespace eurosim;

namespace {

/// Applies one update with team A at Elo eloA against B (1800, no host bonus).
/// Form offsets are huge on purpose: the update must ignore them.
std::pair<double, double> applyUpdate(const model::EloRatingUpdater& updater, const core::Team& a,
                                      double eloA, int goalsA, int goalsB,
                                      std::optional<core::PenaltyShootout> pens = {}) {
    const core::Team b{.id = 1, .code = "BBB"};
    core::TeamState stateA{eloA, 999.0};
    core::TeamState stateB{1800.0, -999.0};
    const core::MatchResult result{.matchNumber = 37,
                                   .stage = core::Stage::RoundOf16,
                                   .teamA = a.id,
                                   .teamB = b.id,
                                   .goalsA = goalsA,
                                   .goalsB = goalsB,
                                   .extraTime = pens.has_value(),
                                   .penalties = pens};
    updater.update(result, a, b, stateA, stateB);
    REQUIRE(stateA.formOffset == 999.0);
    REQUIRE(stateB.formOffset == -999.0);
    return {stateA.currentElo, stateB.currentElo};
}

}  // namespace

TEST_CASE("Goal multiplier follows World Football Elo", "[model][elo]") {
    using U = model::EloRatingUpdater;
    REQUIRE(U::goalMultiplier(0) == 1.0);
    REQUIRE(U::goalMultiplier(1) == 1.0);
    REQUIRE(U::goalMultiplier(-1) == 1.0);
    REQUIRE(U::goalMultiplier(2) == 1.5);
    REQUIRE(U::goalMultiplier(-3) == 1.75);
    REQUIRE(U::goalMultiplier(4) == 1.875);
    REQUIRE(U::goalMultiplier(5) == 2.0);
}

TEST_CASE("Elo expected result matches the Elo formula", "[model][elo]") {
    using U = model::EloRatingUpdater;
    REQUIRE(U::expectedResult(0.0) == 0.5);
    REQUIRE_THAT(U::expectedResult(400.0), Catch::Matchers::WithinAbs(10.0 / 11.0, 1e-12));
    REQUIRE_THAT(U::expectedResult(100.0) + U::expectedResult(-100.0),
                 Catch::Matchers::WithinAbs(1.0, 1e-12));
}

TEST_CASE("Elo updates match hand-computed values", "[model][elo]") {
    const model::EloRatingUpdater u{model::ModelParams{}};
    const core::Team a{.id = 0, .code = "AAA"};
    const core::Team host{.id = 2, .code = "HST", .isHost = true};

    // d = 0, 2:0 -> G = 1.5, dR = 50 * 1.5 * 0.5 = 37.5
    const auto [winA, winB] = applyUpdate(u, a, 1800, 2, 0);
    REQUIRE_THAT(winA, Catch::Matchers::WithinAbs(1837.5, 1e-9));
    REQUIRE_THAT(winB, Catch::Matchers::WithinAbs(1762.5, 1e-9));
    // d = 100, 1:0 -> W_e = 0.64007, dR = 50 * (1 - 0.64007) = 17.99675
    REQUIRE_THAT(applyUpdate(u, a, 1900, 1, 0).first, Catch::Matchers::WithinAbs(1917.99675, 1e-4));
    // host bonus makes d = 100, draw -> dR = 50 * (0.5 - 0.64007) = -7.00325
    REQUIRE_THAT(applyUpdate(u, host, 1800, 1, 1).first,
                 Catch::Matchers::WithinAbs(1792.99675, 1e-4));
    // d = 0, 4:0 -> G = 1.875, B loses 50 * 1.875 * 0.5 = 46.875
    REQUIRE_THAT(applyUpdate(u, a, 1800, 4, 0).second, Catch::Matchers::WithinAbs(1753.125, 1e-9));
    // shoot-out counts as a draw: equal teams keep their rating
    REQUIRE(applyUpdate(u, a, 1800, 1, 1, core::PenaltyShootout{5, 4}).first == 1800.0);
}

TEST_CASE("Static Elo leaves ratings untouched", "[model][elo]") {
    model::ModelParams params;
    params.dynamicElo = false;
    const model::EloRatingUpdater u{params};
    const core::Team a{.id = 0, .code = "AAA"};
    const auto [eloA, eloB] = applyUpdate(u, a, 1900, 3, 0);
    REQUIRE(eloA == 1900.0);
    REQUIRE(eloB == 1800.0);
}

TEST_CASE("Initial state draws form from team volatility", "[model][elo]") {
    const model::EloRatingUpdater u{model::ModelParams{}};
    core::Rng rng(31);

    const core::Team calm{.id = 0, .elo = 1850.0, .volatility = 0.0};
    const auto calmState = u.initialState(calm, rng);
    REQUIRE(calmState.currentElo == 1850.0);
    REQUIRE(calmState.formOffset == 0.0);

    const core::Team moody{.id = 1, .elo = 1700.0, .volatility = 40.0};
    const int n = 100000;
    double sum = 0.0;
    double sumSquares = 0.0;
    for (int i = 0; i < n; ++i) {
        const auto s = u.initialState(moody, rng);
        REQUIRE(s.currentElo == 1700.0);
        sum += s.formOffset;
        sumSquares += s.formOffset * s.formOffset;
    }
    const double mean = sum / n;
    const double sd = std::sqrt(sumSquares / n - mean * mean);
    REQUIRE_THAT(mean, Catch::Matchers::WithinAbs(0.0, 0.5));
    REQUIRE_THAT(sd, Catch::Matchers::WithinRel(40.0, 0.01));
}

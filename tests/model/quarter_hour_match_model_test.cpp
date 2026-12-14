#include "eurosim/model/quarter_hour_match_model.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>

#include "calibration.hpp"

using namespace eurosim;
using model::test::TeamPair;

TEST_CASE("Quarter-hour model is calibrated against the Elo expectation", "[model][calibration]") {
    const model::QuarterHourMatchModel sim{model::ModelParams{}};
    core::Rng rng(200);
    for (const double d : {0.0, 100.0, 200.0, 300.0, 400.0}) {
        INFO("d = " << d);
        REQUIRE_THAT(model::test::expectedScore(sim, d, 100000, rng),
                     Catch::Matchers::WithinAbs(model::test::eloExpectation(d), 0.03));
    }
}

TEST_CASE("Quarter-hour model: equal teams score 6 * (1 - exp(-mu / 6)) goals each", "[model]") {
    // At most one goal per quarter-hour, so the mean is a little below mu.
    const double expected = 6.0 * (1.0 - std::exp(-1.3 / 6.0));
    const model::QuarterHourMatchModel sim{model::ModelParams{}};
    core::Rng rng(200 + 1);
    const TeamPair pair(0.0);
    const auto ctx = pair.context(false);
    const int n = 100000;
    double goalsA = 0.0;
    double goalsB = 0.0;
    for (int i = 0; i < n; ++i) {
        const auto r = sim.play(ctx, 1, rng);
        goalsA += r.goalsA;
        goalsB += r.goalsB;
    }
    REQUIRE_THAT(goalsA / n, Catch::Matchers::WithinAbs(expected, 0.02));
    REQUIRE_THAT(goalsB / n, Catch::Matchers::WithinAbs(expected, 0.02));
}

TEST_CASE("Quarter-hour model: group matches can end goalless and never go to extra time",
          "[model]") {
    const model::QuarterHourMatchModel sim{model::ModelParams{}};
    core::Rng rng(200 + 2);
    const TeamPair pair(0.0);
    const auto ctx = pair.context(false);
    int goalless = 0;
    for (int i = 0; i < 10000; ++i) {
        const auto r = sim.play(ctx, 7, rng);
        REQUIRE(r.matchNumber == 7);
        REQUIRE(r.stage == core::Stage::Group);
        REQUIRE(r.teamA == pair.a.id);
        REQUIRE(r.teamB == pair.b.id);
        REQUIRE_FALSE(r.extraTime);
        REQUIRE_FALSE(r.penalties);
        REQUIRE(r.goalsA <= 6);  // at most one goal per quarter-hour
        REQUIRE(r.goalsB <= 6);
        goalless += r.goalsA == 0 && r.goalsB == 0 ? 1 : 0;
    }
    REQUIRE(goalless > 0);
}

TEST_CASE("Quarter-hour model: knockout matches always produce a winner", "[model]") {
    const model::QuarterHourMatchModel sim{model::ModelParams{}};
    core::Rng rng(200 + 3);
    const TeamPair pair(0.0);
    const auto ctx = pair.context(true);
    int extraTime = 0;
    int shootouts = 0;
    for (int i = 0; i < 10000; ++i) {
        const auto r = sim.play(ctx, 37, rng);
        REQUIRE(r.stage == core::Stage::RoundOf16);
        if (r.penalties) {
            REQUIRE(r.extraTime);
            REQUIRE(r.goalsA == r.goalsB);
            REQUIRE(r.penalties->goalsA != r.penalties->goalsB);
            ++shootouts;
        } else {
            REQUIRE(r.goalsA != r.goalsB);
        }
        extraTime += r.extraTime ? 1 : 0;
        const auto winner = r.winner();
        REQUIRE((winner == pair.a.id || winner == pair.b.id));
    }
    REQUIRE(extraTime > 0);
    REQUIRE(shootouts > 0);
    REQUIRE(shootouts < extraTime);
}

TEST_CASE("Quarter-hour model: extreme Elo gap still yields valid results", "[model]") {
    const model::QuarterHourMatchModel sim{model::ModelParams{}};
    core::Rng rng(200 + 4);
    const TeamPair pair(800.0);  // e.g. 2100 vs 1300: far beyond any real Euro pairing
    const auto ctx = pair.context(true);
    const int n = 10000;
    int favouriteWins = 0;
    for (int i = 0; i < n; ++i) {
        favouriteWins += sim.play(ctx, 51, rng).winner() == pair.a.id ? 1 : 0;
    }
    REQUIRE(favouriteWins / double(n) > 0.95);
}

TEST_CASE("Quarter-hour model: same seed gives the same result", "[model][determinism]") {
    const model::QuarterHourMatchModel sim{model::ModelParams{}};
    const TeamPair pair(120.0);
    const auto ctx = pair.context(true);
    core::Rng first(7);
    core::Rng second(7);
    for (int i = 0; i < 1000; ++i) {
        const auto x = sim.play(ctx, 40, first);
        const auto y = sim.play(ctx, 40, second);
        REQUIRE(x.goalsA == y.goalsA);
        REQUIRE(x.goalsB == y.goalsB);
        REQUIRE(x.penalties.has_value() == y.penalties.has_value());
    }
}

#include "eurosim/model/penalty_shootout_model.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cstdlib>

using namespace eurosim;

TEST_CASE("Conversion probability is clamped", "[model][penalties]") {
    const model::PenaltyShootoutModel m{model::ModelParams{}};
    REQUIRE(m.conversionProbability(0.0, 0.0) == 0.75);
    REQUIRE_THAT(m.conversionProbability(1.0, -1.0), Catch::Matchers::WithinAbs(0.85, 1e-12));
    model::ModelParams wide;
    wide.penaltySkillWeight = 1.0;
    const model::PenaltyShootoutModel w{wide};
    REQUIRE(w.conversionProbability(1.0, -1.0) == 0.95);
    REQUIRE(w.conversionProbability(-1.0, 1.0) == 0.5);
}

TEST_CASE("Shoot-out always has a winner and plausible score", "[model][penalties]") {
    const model::PenaltyShootoutModel m{model::ModelParams{}};
    core::Rng rng(21);
    const core::Team a{.id = 0};
    const core::Team b{.id = 1};
    for (int i = 0; i < 100000; ++i) {
        const auto s = m.shoot(a, b, rng);
        REQUIRE(s.goalsA != s.goalsB);
        REQUIRE(std::abs(s.goalsA - s.goalsB) <= 3);  // early stop: a 5-round lead never exceeds 3
    }
}

TEST_CASE("Equal teams win shoot-outs about half the time", "[model][penalties]") {
    const model::PenaltyShootoutModel m{model::ModelParams{}};
    core::Rng rng(22);
    const core::Team a{.id = 0};
    const core::Team b{.id = 1};
    int winsA = 0;
    const int n = 100000;
    for (int i = 0; i < n; ++i) {
        const auto s = m.shoot(a, b, rng);
        winsA += s.goalsA > s.goalsB ? 1 : 0;
    }
    REQUIRE_THAT(winsA / double(n), Catch::Matchers::WithinAbs(0.5, 0.01));
}

TEST_CASE("Better penalty takers win shoot-outs more often", "[model][penalties]") {
    const model::PenaltyShootoutModel m{model::ModelParams{}};
    core::Rng rng(23);
    const core::Team good{.id = 0, .penaltySkill = 1.0};
    const core::Team poor{.id = 1, .penaltySkill = -1.0};
    int winsGood = 0;
    const int n = 20000;
    for (int i = 0; i < n; ++i) {
        const auto s = m.shoot(good, poor, rng);
        winsGood += s.goalsA > s.goalsB ? 1 : 0;
    }
    REQUIRE(winsGood / double(n) > 0.6);
}

#include "eurosim/core/rng.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>

using eurosim::core::chunkSeed;
using eurosim::core::Rng;

TEST_CASE("Same seed gives the same sequence", "[core][rng][determinism]") {
    Rng a(42);
    Rng b(42);
    for (int i = 0; i < 1000; ++i) {
        REQUIRE(a.nextU64() == b.nextU64());
    }
}

TEST_CASE("Different chunk seeds differ", "[core][rng][determinism]") {
    REQUIRE(chunkSeed(42, 0) != chunkSeed(42, 1));
    REQUIRE(chunkSeed(42, 0) != chunkSeed(43, 0));
}

TEST_CASE("uniform01 stays between 0 inclusive and 1 exclusive", "[core][rng]") {
    Rng rng(1);
    for (int i = 0; i < 100000; ++i) {
        const double u = rng.uniform01();
        REQUIRE(u >= 0.0);
        REQUIRE(u < 1.0);
    }
}

TEST_CASE("Poisson sample mean matches lambda", "[core][rng][calibration]") {
    Rng rng(7);
    constexpr int kSamples = 1'000'000;
    for (const double lambda : {0.5, 1.3, 3.0}) {
        double sum = 0.0;
        for (int i = 0; i < kSamples; ++i) {
            sum += rng.poisson(lambda);
        }
        REQUIRE_THAT(sum / kSamples, Catch::Matchers::WithinRel(lambda, 0.01));
    }
}

TEST_CASE("Poisson with zero lambda returns zero", "[core][rng]") {
    Rng rng(3);
    REQUIRE(rng.poisson(0.0) == 0);
}

TEST_CASE("Normal sample has requested mean and deviation", "[core][rng][calibration]") {
    Rng rng(11);
    constexpr int kSamples = 1'000'000;
    double sum = 0.0;
    double sumOfSquares = 0.0;
    for (int i = 0; i < kSamples; ++i) {
        const double x = rng.normal(10.0, 40.0);
        sum += x;
        sumOfSquares += x * x;
    }
    const double mean = sum / kSamples;
    const double sd = std::sqrt(sumOfSquares / kSamples - mean * mean);
    REQUIRE_THAT(mean, Catch::Matchers::WithinAbs(10.0, 0.2));
    REQUIRE_THAT(sd, Catch::Matchers::WithinRel(40.0, 0.01));
}

TEST_CASE("Normal with zero deviation returns the mean exactly", "[core][rng]") {
    Rng rng(5);
    REQUIRE(rng.normal(0.0, 0.0) == 0.0);
}

#include "eurosim/core/input_error.hpp"
#include "eurosim/core/interfaces.hpp"
#include "eurosim/montecarlo/runner.hpp"
#include "eurosim/testing/fake_tournament.hpp"
#include "eurosim/testing/test_teams.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <atomic>
#include <cstdint>
#include <stdexcept>
#include <tuple>
#include <utility>

using namespace eurosim;

namespace {

class ThrowingTournament final : public core::ITournament {
public:
    void validate(const core::FixedResults& /*fixed*/) const override {}
    core::TournamentOutcome run(const core::FixedResults& /*fixed*/,
                                core::Rng& /*rng*/) const override {
        throw std::runtime_error("boom");
    }
};

// Counts calls through a pointer: the tournament itself stays stateless (AGENTS.md 4.6).
class InvalidTournament final : public core::ITournament {
public:
    explicit InvalidTournament(std::atomic<int>* runCalls) : runCalls_(runCalls) {}
    void validate(const core::FixedResults& /*fixed*/) const override {
        throw core::InputError("results.csv", 3, "match 37 before group stage is complete");
    }
    core::TournamentOutcome run(const core::FixedResults& /*fixed*/,
                                core::Rng& /*rng*/) const override {
        ++*runCalls_;
        return {};
    }

private:
    std::atomic<int>* runCalls_;
};

class FixedResultsSpy final : public core::ITournament {
public:
    FixedResultsSpy(std::atomic<int>* runsWithTwoFixed, std::atomic<int>* validateCalls)
        : inner_(testing::makeTestTeams()), runsWithTwoFixed_(runsWithTwoFixed),
          validateCalls_(validateCalls) {}
    void validate(const core::FixedResults& /*fixed*/) const override { ++*validateCalls_; }
    core::TournamentOutcome run(const core::FixedResults& fixed, core::Rng& rng) const override {
        if (fixed.byMatchNumber.size() == 2) {
            ++*runsWithTwoFixed_;
        }
        return inner_.run(fixed, rng);
    }

private:
    testing::FakeTournament inner_;
    std::atomic<int>* runsWithTwoFixed_;
    std::atomic<int>* validateCalls_;
};

}  // namespace

TEST_CASE("Results do not depend on the number of threads", "[montecarlo][determinism]") {
    const testing::FakeTournament t(testing::makeTestTeams());
    const auto one = montecarlo::Runner(t, {.runs = 10000, .threads = 1, .seed = 42}).run({});
    const auto eight = montecarlo::Runner(t, {.runs = 10000, .threads = 8, .seed = 42}).run({});
    REQUIRE(one == eight);
}

TEST_CASE("Different seeds give different results", "[montecarlo][determinism]") {
    const testing::FakeTournament t(testing::makeTestTeams());
    const auto a = montecarlo::Runner(t, {.runs = 2000, .threads = 2, .seed = 1}).run({});
    const auto b = montecarlo::Runner(t, {.runs = 2000, .threads = 2, .seed = 2}).run({});
    REQUIRE_FALSE(a == b);
}

TEST_CASE("Run count is exact for uneven chunks and many threads", "[montecarlo]") {
    const testing::FakeTournament t(testing::makeTestTeams());
    for (const auto& [runs, threads] :
         {std::pair<std::int64_t, int>{10500, 4}, std::pair<std::int64_t, int>{1500, 8},
          std::pair<std::int64_t, int>{1, 0}}) {
        const auto s = montecarlo::Runner(t, {.runs = runs, .threads = threads, .seed = 7}).run({});
        REQUIRE(s.runs() == runs);
    }
}

TEST_CASE("Worker exception reaches the caller", "[montecarlo]") {
    const ThrowingTournament t;
    const montecarlo::Runner runner(t, {.runs = 5000, .threads = 4, .seed = 1});
    REQUIRE_THROWS_WITH(runner.run({}), "boom");
}

TEST_CASE("Validation runs once before any tournament", "[montecarlo]") {
    std::atomic<int> runCalls{0};
    const InvalidTournament invalid(&runCalls);
    const montecarlo::Runner runner(invalid, {.runs = 100, .threads = 2, .seed = 1});
    REQUIRE_THROWS_AS(runner.run({}), core::InputError);
    REQUIRE(runCalls == 0);

    std::atomic<int> runsWithTwoFixed{0};
    std::atomic<int> validateCalls{0};
    const FixedResultsSpy spy(&runsWithTwoFixed, &validateCalls);
    std::ignore = montecarlo::Runner(spy, {.runs = 3000, .threads = 4, .seed = 1}).run({});
    REQUIRE(validateCalls == 1);
}

TEST_CASE("Fixed results are passed to every tournament run", "[montecarlo]") {
    std::atomic<int> runsWithTwoFixed{0};
    std::atomic<int> validateCalls{0};
    const FixedResultsSpy spy(&runsWithTwoFixed, &validateCalls);
    core::FixedResults fixed;
    fixed.byMatchNumber.emplace(1, core::MatchResult{.matchNumber = 1, .teamA = 0, .teamB = 1});
    fixed.byMatchNumber.emplace(2, core::MatchResult{.matchNumber = 2, .teamA = 2, .teamB = 3});
    const auto s = montecarlo::Runner(spy, {.runs = 2500, .threads = 3, .seed = 1}).run(fixed);
    REQUIRE(s.runs() == 2500);
    REQUIRE(runsWithTwoFixed == 2500);
}

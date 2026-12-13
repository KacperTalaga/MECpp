#include "eurosim/core/interfaces.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace eurosim::core;

namespace {

// Minimal implementation proves the interface is implementable and usable through a base reference.
struct AlwaysHomeWin final : IMatchSimulator {
    MatchResult play(const MatchContext& c, int n, Rng& /*rng*/) const override {
        return {.matchNumber = n,
                .stage = c.stage,
                .teamA = c.a.id,
                .teamB = c.b.id,
                .goalsA = 1,
                .goalsB = 0};
    }
};

}  // namespace

TEST_CASE("Match simulator is usable through the interface", "[core]") {
    const Team a{.id = 0, .code = "AAA"};
    const Team b{.id = 1, .code = "BBB"};
    const TeamState s{1500.0, 0.0};
    Rng rng(1);
    const AlwaysHomeWin homeWin{};
    const IMatchSimulator& sim = homeWin;
    const MatchResult r = sim.play(MatchContext{a, b, s, s, Stage::Group, false}, 1, rng);
    REQUIRE(r.winner() == 0);
}

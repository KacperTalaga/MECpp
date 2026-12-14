#pragma once

#include "eurosim/core/interfaces.hpp"
#include "eurosim/core/match.hpp"
#include "eurosim/core/rng.hpp"
#include "eurosim/core/team.hpp"

#include <cmath>
#include <functional>

namespace eurosim::model::test {

inline constexpr double kBaseElo = 1800.0;

/// Two non-host teams whose Elo differs by d (A is stronger for d > 0).
struct TeamPair {
    core::Team a{.id = 0, .code = "AAA"};
    core::Team b{.id = 1, .code = "BBB"};
    core::TeamState stateA{};
    core::TeamState stateB{};

    explicit TeamPair(double d) : stateA{kBaseElo + d, 0.0}, stateB{kBaseElo, 0.0} {
        a.elo = stateA.currentElo;
        b.elo = stateB.currentElo;
    }

    [[nodiscard]] core::MatchContext context(bool knockout) const {
        return core::MatchContext{
            a, b, stateA, stateB, knockout ? core::Stage::RoundOf16 : core::Stage::Group, knockout};
    }
};

/// Elo expected score of the stronger side: 1 / (10^(-d/400) + 1).
[[nodiscard]] inline double eloExpectation(double d) {
    return 1.0 / (std::pow(10.0, -d / 400.0) + 1.0);
}

/// Plays n group-stage matches between two teams whose effective Elo differs by d;
/// returns P(win A) + 0.5 * P(draw).
[[nodiscard]] inline double expectedScore(const core::IMatchSimulator& sim, double d, int n,
                                          core::Rng& rng) {
    const TeamPair pair(d);
    const auto ctx = pair.context(false);
    double score = 0.0;
    for (int i = 0; i < n; ++i) {
        const auto r = sim.play(ctx, 1, rng);
        score += r.goalsA > r.goalsB ? 1.0 : (r.goalsA == r.goalsB ? 0.5 : 0.0);
    }
    return score / n;
}

}  // namespace eurosim::model::test

#pragma once

#include "eurosim/core/interfaces.hpp"

#include <map>
#include <optional>

namespace eurosim::testing {

/// Score returned by ScriptedMatchSimulator for one match number.
struct ScriptedScore {
    int goalsA = 0;
    int goalsB = 0;
    bool extraTime = false;
    std::optional<core::PenaltyShootout> penalties{};
};

/// Deterministic match simulator for tests. Returns scripted scores by match number;
/// unscripted matches: the team with higher (currentElo + formOffset) wins 1–0;
/// equal strength gives 0–0, or in a knockout 1–1 a.e.t. and 5–4 on penalties for team A.
/// Never consumes randomness.
class ScriptedMatchSimulator final : public core::IMatchSimulator {
public:
    explicit ScriptedMatchSimulator(std::map<int, ScriptedScore> byMatchNumber = {});

    [[nodiscard]] core::MatchResult play(const core::MatchContext& context, int matchNumber,
                                         core::Rng& rng) const override;

private:
    std::map<int, ScriptedScore> byMatchNumber_;
};

}  // namespace eurosim::testing

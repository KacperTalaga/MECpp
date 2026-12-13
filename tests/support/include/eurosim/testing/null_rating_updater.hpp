#pragma once

#include "eurosim/core/interfaces.hpp"

namespace eurosim::testing {

/// Rating updater that keeps ratings static: initialState = {team.elo, 0.0}; update does nothing.
class NullRatingUpdater final : public core::IRatingUpdater {
public:
    [[nodiscard]] core::TeamState initialState(const core::Team& team,
                                               core::Rng& /*rng*/) const override {
        return {.currentElo = team.elo, .formOffset = 0.0};
    }

    void update(const core::MatchResult& /*result*/, const core::Team& /*a*/,
                const core::Team& /*b*/, core::TeamState& /*stateA*/,
                core::TeamState& /*stateB*/) const override {}
};

}  // namespace eurosim::testing

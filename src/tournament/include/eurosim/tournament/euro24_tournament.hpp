#pragma once

#include "eurosim/core/interfaces.hpp"
#include "eurosim/core/match.hpp"
#include "eurosim/core/rng.hpp"
#include "eurosim/core/team.hpp"

#include <vector>

namespace eurosim::tournament {

/// The UEFA EURO 2024 tournament: 6 groups of 4, the best 4 third-placed teams, knockout
/// rounds from the round of 16 to the final. Matches are played by the injected simulator;
/// fixed results ("what if" scenarios) replace simulated ones.
/// Thread safety: stateless; one instance may be shared by all simulating threads.
class Euro24Tournament final : public core::ITournament {
public:
    /// References must outlive the tournament. teams must satisfy the TeamId invariant
    /// (teams[i].id == i, i == group * 4 + position - 1) and contain exactly 24 teams.
    Euro24Tournament(const std::vector<core::Team>& teams, const core::IMatchSimulator& simulator,
                     const core::IRatingUpdater& ratingUpdater);

    /// Checks fixed results against the schedule and the bracket (design doc 6.5):
    /// group results must match the scheduled pair, knockout results need all matches that
    /// decide their pairing to be fixed too, must match the computed pair and have a winner.
    /// Either orientation of a pair (A–B or B–A) is accepted.
    /// @throws core::InputError ("results", 0, "match <n>: …") on the first inconsistency
    void validate(const core::FixedResults& fixed) const override;

    /// Plays one tournament. Order (fixed for determinism): initialState for teams 0..23,
    /// then matches 1..51 ascending; after every match, fixed or simulated, the rating
    /// updater is called. Fixed results are normalised to the orientation of the fixture.
    /// Precondition: validate(fixed) succeeded.
    [[nodiscard]] core::TournamentOutcome run(const core::FixedResults& fixed,
                                              core::Rng& rng) const override;

private:
    const std::vector<core::Team>& teams_;
    const core::IMatchSimulator& simulator_;
    const core::IRatingUpdater& ratingUpdater_;
};

}  // namespace eurosim::tournament

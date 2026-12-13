#pragma once

#include "eurosim/core/interfaces.hpp"
#include "eurosim/core/team.hpp"

#include <vector>

namespace eurosim::testing {

/// Produces a structurally valid random outcome without real football rules:
/// each group order is a random permutation; thirds of groups A–D qualify;
/// R16 pairs qualifiers in a fixed order, every knockout match is won 1–0 by a random side.
/// `matches` contains only matches 37–51. validate() accepts everything; fixed results are ignored.
class FakeTournament final : public core::ITournament {
public:
    /// Precondition (assert): teams follow the id invariant and there are kTeamCount of them.
    explicit FakeTournament(std::vector<core::Team> teams);

    void validate(const core::FixedResults& fixed) const override;

    [[nodiscard]] core::TournamentOutcome run(const core::FixedResults& fixed,
                                              core::Rng& rng) const override;

private:
    std::vector<core::Team> teams_;
};

}  // namespace eurosim::testing

#pragma once

#include "eurosim/core/interfaces.hpp"
#include "eurosim/core/team.hpp"
#include "eurosim/montecarlo/stats.hpp"

#include <ostream>
#include <span>

namespace eurosim::report {

// All functions expect teams[i].id == i (core invariant) and Stats with runs() > 0.
// Percentages are printed with one decimal and do not depend on the global locale.

/// Table sorted by P(champion) desc, then code:
/// CODE GRP ELO R16 QF SF FINAL WIN (95% CI).
void printSummary(std::ostream& out, const montecarlo::Stats& stats,
                  std::span<const core::Team> teams);

/// Per group: 4×4 matrix of P(place) plus P(advance as third).
void printGroups(std::ostream& out, const montecarlo::Stats& stats,
                 std::span<const core::Team> teams);

/// The count most frequent final pairings with their probability.
void printTopFinals(std::ostream& out, const montecarlo::Stats& stats,
                    std::span<const core::Team> teams, int count = 5);

/// The count most frequent round of 16 opponents of team.
void printRoundOf16Opponents(std::ostream& out, const montecarlo::Stats& stats,
                             std::span<const core::Team> teams, core::TeamId team, int count = 5);

/// One tournament: all played matches ("M37 R16   GER 2-1 DEN a.e.t., pens 5-4"),
/// final group tables and the champion.
void printSingleTournament(std::ostream& out, const core::TournamentOutcome& outcome,
                           std::span<const core::Team> teams);

}  // namespace eurosim::report

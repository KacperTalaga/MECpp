#pragma once

#include "eurosim/core/match.hpp"
#include "eurosim/core/rng.hpp"
#include "eurosim/core/team.hpp"
#include "eurosim/core/types.hpp"

#include <array>
#include <map>
#include <vector>

namespace eurosim::core {

/// Simulates single matches.
/// Thread safety: one instance is shared by all simulating threads, so implementations
/// must be stateless in play() (const, no mutable members, no caches).
class IMatchSimulator {
public:
    virtual ~IMatchSimulator() = default;

    /// Simulates one match. In a knockout match (context.knockout) the result must have a
    /// winner: a draw after extra time requires penalties.
    /// @param matchNumber UEFA match number (1–51), copied into the result
    [[nodiscard]] virtual MatchResult play(const MatchContext& context, int matchNumber,
                                           Rng& rng) const = 0;
};

/// Creates and updates the per-run state of teams (dynamic Elo, form).
/// Thread safety: shared by all threads; must be stateless in its const methods.
class IRatingUpdater {
public:
    virtual ~IRatingUpdater() = default;

    /// State of a team at the start of one tournament run (may draw a random form offset).
    [[nodiscard]] virtual TeamState initialState(const Team& team, Rng& rng) const = 0;

    /// Updates both teams' states after a match.
    virtual void update(const MatchResult& result, const Team& a, const Team& b, TeamState& stateA,
                        TeamState& stateB) const = 0;
};

/// Results fixed by the user ("what if" scenario or already played matches).
struct FixedResults {
    std::map<int, MatchResult> byMatchNumber;  ///< key: UEFA match number 1–51
};

/// Complete outcome of one simulated tournament.
struct TournamentOutcome {
    /// Final group tables: [group index][place - 1].
    std::array<std::array<TeamId, kTeamsPerGroup>, kGroupCount> groupStandings{};
    /// The four qualified third-placed teams, ordered by the third-place ranking.
    std::array<TeamId, 4> qualifiedThirds{};
    /// All played matches in ascending matchNumber.
    std::vector<MatchResult> matches;
    /// Furthest stage reached per TeamId (Stage::Group = eliminated in the group stage).
    std::array<Stage, kTeamCount> reached{};
    TeamId champion = 0;
};

/// A tournament format that can be simulated many times.
/// Thread safety: shared by all threads; must be stateless in its const methods.
class ITournament {
public:
    virtual ~ITournament() = default;

    /// Checks fixed results against the format.
    /// @throws InputError if the fixed results are inconsistent with the format.
    virtual void validate(const FixedResults& fixed) const = 0;

    /// Plays one tournament; fixed results are used instead of simulating those matches.
    /// Precondition: validate(fixed) succeeded.
    [[nodiscard]] virtual TournamentOutcome run(const FixedResults& fixed, Rng& rng) const = 0;
};

}  // namespace eurosim::core

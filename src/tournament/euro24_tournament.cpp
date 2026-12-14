#include "eurosim/tournament/euro24_tournament.hpp"

#include "eurosim/core/types.hpp"
#include "eurosim/tournament/bracket.hpp"
#include "eurosim/tournament/euro24_format.hpp"
#include "eurosim/tournament/standings.hpp"
#include "eurosim/tournament/third_place.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <map>
#include <span>
#include <utility>

namespace eurosim::tournament {

namespace {

using GroupTable = std::array<core::TeamId, 4>;
using Standings = std::array<GroupTable, core::kGroupCount>;
using GroupMatches = std::array<std::vector<core::MatchResult>, core::kGroupCount>;

inline constexpr std::size_t kThirdPlace = 2;

std::size_t index(int value) {
    return static_cast<std::size_t>(value);
}

core::TeamId teamAt(int group, int position) {
    return static_cast<core::TeamId>(group * core::kTeamsPerGroup + position - 1);
}

GroupTable groupTeams(int group) {
    return {teamAt(group, 1), teamAt(group, 2), teamAt(group, 3), teamAt(group, 4)};
}

bool samePair(const core::MatchResult& result, core::TeamId teamA, core::TeamId teamB) {
    return (result.teamA == teamA && result.teamB == teamB) ||
           (result.teamA == teamB && result.teamB == teamA);
}

/// The fixed result in the orientation teamA–teamB: goals and penalties are swapped when the
/// file lists the teams the other way round.
core::MatchResult normalised(const core::MatchResult& fixed, core::Stage stage, core::TeamId teamA,
                             core::TeamId teamB) {
    assert(samePair(fixed, teamA, teamB));
    core::MatchResult result = fixed;
    result.stage = stage;
    if (fixed.teamA != teamA) {
        result.teamA = teamA;
        result.teamB = teamB;
        std::swap(result.goalsA, result.goalsB);
        if (result.penalties) {
            std::swap(result.penalties->goalsA, result.penalties->goalsB);
        }
    }
    return result;
}

Standings rankGroups(const GroupMatches& matches, std::span<const core::Team> teams) {
    Standings standings{};
    for (int g = 0; g < core::kGroupCount; ++g) {
        standings[index(g)] = rankGroup(groupTeams(g), matches[index(g)], teams);
    }
    return standings;
}

std::array<core::TeamId, 4> qualifiedThirds(const Standings& standings, const GroupMatches& matches,
                                            std::span<const core::Team> teams) {
    std::array<StandingRow, core::kGroupCount> thirdRows{};
    for (int g = 0; g < core::kGroupCount; ++g) {
        const GroupTable all = groupTeams(g);
        thirdRows[index(g)] = computeRow(standings[index(g)][kThirdPlace], matches[index(g)], all);
    }
    return rankThirds(thirdRows, teams);
}

}  // namespace

Euro24Tournament::Euro24Tournament(const std::vector<core::Team>& teams,
                                   const core::IMatchSimulator& simulator,
                                   const core::IRatingUpdater& ratingUpdater)
    : teams_(teams), simulator_(simulator), ratingUpdater_(ratingUpdater) {
    assert(teams_.size() == static_cast<std::size_t>(core::kTeamCount));
    for (std::size_t i = 0; i < teams_.size(); ++i) {
        assert(static_cast<std::size_t>(teams_[i].id) == i);
        assert(static_cast<int>(i) == core::groupIndex(teams_[i].group) * core::kTeamsPerGroup +
                                          teams_[i].groupPosition - 1);
    }
}

core::TournamentOutcome Euro24Tournament::run(const core::FixedResults& fixed,
                                              core::Rng& rng) const {
    std::array<core::TeamState, core::kTeamCount> states{};
    for (std::size_t i = 0; i < teams_.size(); ++i) {
        states[i] = ratingUpdater_.initialState(teams_[i], rng);
    }

    core::TournamentOutcome outcome;
    outcome.matches.reserve(core::kMatchCount);
    outcome.reached.fill(core::Stage::Group);

    const auto play = [&](int matchNumber, core::TeamId teamA, core::TeamId teamB) {
        const core::Stage stage = core::stageOfMatch(matchNumber);
        const core::Team& a = teams_[teamA];
        const core::Team& b = teams_[teamB];
        core::TeamState& stateA = states[teamA];
        core::TeamState& stateB = states[teamB];

        core::MatchResult result;
        if (const auto it = fixed.byMatchNumber.find(matchNumber);
            it != fixed.byMatchNumber.end()) {
            result = normalised(it->second, stage, teamA, teamB);
        } else {
            const core::MatchContext context{.a = a,
                                             .b = b,
                                             .stateA = stateA,
                                             .stateB = stateB,
                                             .stage = stage,
                                             .knockout = stage != core::Stage::Group};
            result = simulator_.play(context, matchNumber, rng);
        }
        ratingUpdater_.update(result, a, b, stateA, stateB);
        outcome.matches.push_back(result);
        if (stage != core::Stage::Group) {
            outcome.reached[teamA] = stage;
            outcome.reached[teamB] = stage;
        }
        return result;
    };

    // Group stage, matches 1–36 (kGroupFixtures is sorted by match number).
    GroupMatches groupMatches;
    for (const GroupFixture& f : kGroupFixtures) {
        groupMatches[index(f.group)].push_back(
            play(f.matchNumber, teamAt(f.group, f.positionA), teamAt(f.group, f.positionB)));
    }
    outcome.groupStandings = rankGroups(groupMatches, teams_);
    outcome.qualifiedThirds = qualifiedThirds(outcome.groupStandings, groupMatches, teams_);

    // Knockout stage, matches 37–51.
    std::map<int, core::TeamId> winners;
    for (const Fixture& f :
         roundOf16Fixtures(outcome.groupStandings, outcome.qualifiedThirds, teams_)) {
        winners[f.matchNumber] = play(f.matchNumber, f.teamA, f.teamB).winner();
    }
    const auto playFeeder = [&](const FeederMatch& feeder) {
        const Fixture f = feederFixture(feeder, winners);
        winners[f.matchNumber] = play(f.matchNumber, f.teamA, f.teamB).winner();
    };
    std::ranges::for_each(kQuarterFinals, playFeeder);
    std::ranges::for_each(kSemiFinals, playFeeder);
    playFeeder(kFinal);

    outcome.champion = winners.at(kFinal.matchNumber);
    assert(outcome.matches.size() == static_cast<std::size_t>(core::kMatchCount));
    return outcome;
}

void Euro24Tournament::validate(const core::FixedResults& /*fixed*/) const {
    // TODO(osoba-b): Task B6 — check fixed results against the schedule and the bracket.
}

}  // namespace eurosim::tournament

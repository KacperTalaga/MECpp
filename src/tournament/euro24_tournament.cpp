#include "eurosim/tournament/euro24_tournament.hpp"

#include "eurosim/core/input_error.hpp"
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
#include <optional>
#include <set>
#include <span>
#include <string>
#include <utility>

namespace eurosim::tournament {

namespace {

using GroupTable = std::array<core::TeamId, 4>;
using Standings = std::array<GroupTable, core::kGroupCount>;
using GroupMatches = std::array<std::vector<core::MatchResult>, core::kGroupCount>;

inline constexpr std::size_t kThirdPlace = 2;
inline constexpr const char* kResultsSource = "results";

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

[[noreturn]] void reject(int matchNumber, const std::string& problem) {
    throw core::InputError(kResultsSource, 0,
                           "match " + std::to_string(matchNumber) + ": " + problem);
}

/// Groups whose final tables decide the pairing of round-of-16 match `r16`.
std::set<int> groupsDeciding(const RoundOf16Match& r16) {
    if (r16.b.kind == SlotKind::ThirdPlace) {
        // Which thirds qualify depends on every group.
        std::set<int> all;
        for (int g = 0; g < core::kGroupCount; ++g) {
            all.insert(g);
        }
        return all;
    }
    return {r16.a.group, r16.b.group};
}

/// Group winner or runner-up filling `slot`. Precondition (assert): not a third-place slot.
core::TeamId slotTeam(const Standings& standings, const Slot& slot) {
    assert(slot.kind != SlotKind::ThirdPlace);
    return standings[index(slot.group)][slot.kind == SlotKind::Winner ? 0 : 1];
}

std::optional<FeederMatch> feederOf(int matchNumber) {
    for (const FeederMatch& m : kQuarterFinals) {
        if (m.matchNumber == matchNumber) {
            return m;
        }
    }
    for (const FeederMatch& m : kSemiFinals) {
        if (m.matchNumber == matchNumber) {
            return m;
        }
    }
    if (kFinal.matchNumber == matchNumber) {
        return kFinal;
    }
    return std::nullopt;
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

void Euro24Tournament::validate(const core::FixedResults& fixed) const {
    // Fixed group results normalised to the fixture orientation, by group.
    GroupMatches groupMatches;
    std::array<int, core::kGroupCount> fixedInGroup{};
    std::map<int, core::TeamId> winners;
    std::optional<Standings> standings;
    std::optional<std::array<core::TeamId, 4>> thirds;

    // std::map iterates in ascending match number, so every match that decides a knockout
    // pairing has already been checked when the knockout match is reached.
    for (const auto& [matchNumber, result] : fixed.byMatchNumber) {
        if (matchNumber < 1 || matchNumber > core::kMatchCount) {
            reject(matchNumber, "match number must be between 1 and 51");
        }
        if (result.matchNumber != matchNumber) {
            reject(matchNumber, "result is stored under a different match number");
        }
        if (static_cast<std::size_t>(result.teamA) >= teams_.size() ||
            static_cast<std::size_t>(result.teamB) >= teams_.size() ||
            result.teamA == result.teamB) {
            reject(matchNumber, "invalid teams");
        }
        if (result.goalsA < 0 || result.goalsB < 0) {
            reject(matchNumber, "goals cannot be negative");
        }
        const std::string pair = teams_[result.teamA].code + "-" + teams_[result.teamB].code;

        if (matchNumber <= core::kGroupMatchCount) {
            const GroupFixture& f = kGroupFixtures[index(matchNumber - 1)];
            const core::TeamId teamA = teamAt(f.group, f.positionA);
            const core::TeamId teamB = teamAt(f.group, f.positionB);
            if (!samePair(result, teamA, teamB)) {
                reject(matchNumber, pair + " is not scheduled; expected " + teams_[teamA].code +
                                        "-" + teams_[teamB].code);
            }
            if (result.extraTime || result.penalties) {
                reject(matchNumber, "group matches have no extra time or penalties");
            }
            groupMatches[index(f.group)].push_back(
                normalised(result, core::Stage::Group, teamA, teamB));
            ++fixedInGroup[index(f.group)];
            continue;
        }

        // Knockout match: it must have a winner.
        if (result.isDraw() &&
            (!result.penalties || result.penalties->goalsA == result.penalties->goalsB)) {
            reject(matchNumber, "a drawn knockout match needs a decisive penalty shoot-out");
        }
        if (result.penalties && !result.isDraw()) {
            reject(matchNumber, "penalties are only possible after a draw");
        }
        if (result.penalties && !result.extraTime) {
            reject(matchNumber, "penalties are only possible after extra time");
        }

        Fixture expected{};
        if (const auto feeder = feederOf(matchNumber)) {
            for (const int dependency : {feeder->winnerOfA, feeder->winnerOfB}) {
                if (!winners.contains(dependency)) {
                    reject(matchNumber, "its pairing depends on match " +
                                            std::to_string(dependency) + ", which is not fixed");
                }
            }
            expected = feederFixture(*feeder, winners);
        } else {
            const auto r16 =
                std::ranges::find(kRoundOf16, matchNumber, &RoundOf16Match::matchNumber);
            assert(r16 != kRoundOf16.end());
            for (const int g : groupsDeciding(*r16)) {
                if (fixedInGroup[index(g)] != core::kTeamsPerGroup + 2) {
                    reject(matchNumber,
                           std::string("its pairing depends on all matches of group ") +
                               core::groupLetter(g) + ", which are not all fixed");
                }
            }
            // Groups that are not fully fixed cannot change this pairing (checked above),
            // so ranking them from the partial results is harmless.
            if (!standings) {
                standings = rankGroups(groupMatches, teams_);
            }
            if (r16->b.kind == SlotKind::ThirdPlace) {
                // All groups are fixed here, so the whole round of 16 is known.
                if (!thirds) {
                    thirds = qualifiedThirds(*standings, groupMatches, teams_);
                }
                const auto fixtures = roundOf16Fixtures(*standings, *thirds, teams_);
                expected = fixtures[index(matchNumber - kRoundOf16.front().matchNumber)];
            } else {
                expected = Fixture{.matchNumber = matchNumber,
                                   .stage = core::Stage::RoundOf16,
                                   .teamA = slotTeam(*standings, r16->a),
                                   .teamB = slotTeam(*standings, r16->b)};
            }
        }

        if (!samePair(result, expected.teamA, expected.teamB)) {
            reject(matchNumber, pair + " does not match the bracket; expected " +
                                    teams_[expected.teamA].code + "-" +
                                    teams_[expected.teamB].code);
        }
        winners[matchNumber] = result.winner();
    }
}

}  // namespace eurosim::tournament

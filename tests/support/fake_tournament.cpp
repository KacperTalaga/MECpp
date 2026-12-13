#include "eurosim/testing/fake_tournament.hpp"

#include "eurosim/core/match.hpp"
#include "eurosim/core/types.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <utility>

namespace eurosim::testing {

namespace {

inline constexpr int kQualifiedThirdCount = 4;
inline constexpr int kFirstKnockoutMatch = core::kGroupMatchCount + 1;
inline constexpr int kRoundOf16TeamCount = 16;

void shuffle(std::array<core::TeamId, core::kTeamsPerGroup>& ids, core::Rng& rng) {
    // Fisher–Yates; modulo bias is irrelevant for a test double.
    for (std::size_t i = ids.size() - 1; i > 0; --i) {
        const auto j = static_cast<std::size_t>(rng.nextU64() % (i + 1));
        std::swap(ids[i], ids[j]);
    }
}

}  // namespace

FakeTournament::FakeTournament(std::vector<core::Team> teams) : teams_(std::move(teams)) {
    assert(teams_.size() == static_cast<std::size_t>(core::kTeamCount));
}

void FakeTournament::validate(const core::FixedResults& /*fixed*/) const {}

core::TournamentOutcome FakeTournament::run(const core::FixedResults& /*fixed*/,
                                            core::Rng& rng) const {
    core::TournamentOutcome outcome;
    outcome.reached.fill(core::Stage::Group);

    for (int g = 0; g < core::kGroupCount; ++g) {
        auto& standing = outcome.groupStandings[static_cast<std::size_t>(g)];
        for (int p = 0; p < core::kTeamsPerGroup; ++p) {
            const auto index = static_cast<std::size_t>(g * core::kTeamsPerGroup + p);
            standing[static_cast<std::size_t>(p)] = teams_[index].id;
        }
        shuffle(standing, rng);
    }

    // Qualifiers in a fixed order: winners A–F, runners-up A–F, thirds of A–D.
    std::vector<core::TeamId> round;
    round.reserve(kRoundOf16TeamCount);
    for (std::size_t place = 0; place < 2; ++place) {
        for (const auto& standing : outcome.groupStandings) {
            round.push_back(standing[place]);
        }
    }
    for (std::size_t g = 0; g < kQualifiedThirdCount; ++g) {
        outcome.qualifiedThirds[g] = outcome.groupStandings[g][2];
        round.push_back(outcome.qualifiedThirds[g]);
    }

    int matchNumber = kFirstKnockoutMatch;
    while (round.size() > 1) {
        std::vector<core::TeamId> winners;
        winners.reserve(round.size() / 2);
        for (std::size_t i = 0; i + 1 < round.size(); i += 2) {
            const bool teamAWins = rng.bernoulli(0.5);
            const core::MatchResult result{.matchNumber = matchNumber,
                                           .stage = core::stageOfMatch(matchNumber),
                                           .teamA = round[i],
                                           .teamB = round[i + 1],
                                           .goalsA = teamAWins ? 1 : 0,
                                           .goalsB = teamAWins ? 0 : 1};
            outcome.reached[result.teamA] = result.stage;
            outcome.reached[result.teamB] = result.stage;
            outcome.matches.push_back(result);
            winners.push_back(result.winner());
            ++matchNumber;
        }
        round = std::move(winners);
    }
    outcome.champion = round.front();
    return outcome;
}

}  // namespace eurosim::testing

#include "eurosim/montecarlo/stats.hpp"

#include "eurosim/core/match.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <type_traits>

namespace eurosim::montecarlo {

namespace {

inline constexpr double kZ95 = 1.96;  // two-sided 95% quantile of the standard normal

[[nodiscard]] std::size_t index(core::TeamId team) {
    assert(team < core::kTeamCount);
    return static_cast<std::size_t>(team);
}

template <typename Array>
void addInto(Array& target, const Array& source) {
    for (std::size_t i = 0; i < target.size(); ++i) {
        if constexpr (std::is_arithmetic_v<typename Array::value_type>) {
            target[i] += source[i];
        } else {
            addInto(target[i], source[i]);
        }
    }
}

}  // namespace

Estimate estimate(std::int64_t count, std::int64_t runs) {
    assert(runs > 0);
    assert(count >= 0 && count <= runs);
    const double n = static_cast<double>(runs);
    const double p = static_cast<double>(count) / n;
    const double halfWidth = kZ95 * std::sqrt(p * (1.0 - p) / n);
    return {.p = p,
            .ciLow = std::clamp(p - halfWidth, 0.0, 1.0),
            .ciHigh = std::clamp(p + halfWidth, 0.0, 1.0)};
}

void Stats::record(const core::TournamentOutcome& outcome) {
    ++runs_;

    for (std::size_t team = 0; team < kTeams; ++team) {
        const auto furthest = static_cast<std::size_t>(outcome.reached[team]);
        for (std::size_t stage = 0; stage <= furthest; ++stage) {
            ++reached_[team][stage];
        }
    }
    ++champion_[index(outcome.champion)];

    for (const auto& standing : outcome.groupStandings) {
        for (std::size_t place = 0; place < kPlaces; ++place) {
            ++groupPosition_[index(standing[place])][place];
        }
    }
    for (const core::TeamId third : outcome.qualifiedThirds) {
        ++advancedAsThird_[index(third)];
    }

    for (const auto& match : outcome.matches) {
        if (match.stage == core::Stage::RoundOf16) {
            ++roundOf16Opponent_[index(match.teamA)][index(match.teamB)];
            ++roundOf16Opponent_[index(match.teamB)][index(match.teamA)];
        } else if (match.stage == core::Stage::Final) {
            ++finals_[std::minmax(match.teamA, match.teamB)];
        }
    }
}

void Stats::merge(const Stats& other) {
    runs_ += other.runs_;
    addInto(reached_, other.reached_);
    addInto(champion_, other.champion_);
    addInto(groupPosition_, other.groupPosition_);
    addInto(advancedAsThird_, other.advancedAsThird_);
    addInto(roundOf16Opponent_, other.roundOf16Opponent_);
    for (const auto& [pair, count] : other.finals_) {
        finals_[pair] += count;
    }
}

std::int64_t Stats::reachedCount(core::TeamId team, core::Stage stage) const {
    return reached_[index(team)][static_cast<std::size_t>(stage)];
}

std::int64_t Stats::championCount(core::TeamId team) const {
    return champion_[index(team)];
}

std::int64_t Stats::groupPositionCount(core::TeamId team, int place) const {
    assert(place >= 1 && place <= core::kTeamsPerGroup);
    return groupPosition_[index(team)][static_cast<std::size_t>(place - 1)];
}

std::int64_t Stats::advancedAsThirdCount(core::TeamId team) const {
    return advancedAsThird_[index(team)];
}

std::int64_t Stats::roundOf16OpponentCount(core::TeamId team, core::TeamId opponent) const {
    return roundOf16Opponent_[index(team)][index(opponent)];
}

}  // namespace eurosim::montecarlo

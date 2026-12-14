#include "eurosim/tournament/third_place.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>

namespace eurosim::tournament {

std::array<core::TeamId, 4> rankThirds(const std::array<StandingRow, 6>& thirdRows,
                                       std::span<const core::Team> teams) {
    std::array<StandingRow, 6> rows = thirdRows;
    std::ranges::sort(rows, [&](const StandingRow& lhs, const StandingRow& rhs) {
        if (lhs.points() != rhs.points()) {
            return lhs.points() > rhs.points();
        }
        if (lhs.goalDiff() != rhs.goalDiff()) {
            return lhs.goalDiff() > rhs.goalDiff();
        }
        if (lhs.goalsFor != rhs.goalsFor) {
            return lhs.goalsFor > rhs.goalsFor;
        }
        if (lhs.wins != rhs.wins) {
            return lhs.wins > rhs.wins;
        }
        // Art. 18.03 (e) fair play is skipped; replaced by the higher pre-tournament Elo.
        const core::Team& teamA = teams[static_cast<std::size_t>(lhs.team)];
        const core::Team& teamB = teams[static_cast<std::size_t>(rhs.team)];
        if (teamA.elo != teamB.elo) {
            return teamA.elo > teamB.elo;
        }
        return teamA.code < teamB.code;
    });
    return {rows[0].team, rows[1].team, rows[2].team, rows[3].team};
}

std::string thirdPlaceKey(const std::array<core::TeamId, 4>& qualified,
                          std::span<const core::Team> teams) {
    std::string key;
    for (const core::TeamId id : qualified) {
        key += teams[static_cast<std::size_t>(id)].group;
    }
    std::ranges::sort(key);
    return key;
}

const ThirdPlaceAllocation& allocationFor(std::string_view key) {
    const auto it = std::ranges::find(kThirdPlaceAllocations, key, &ThirdPlaceAllocation::groups);
    assert(it != kThirdPlaceAllocations.end() && "unknown third-place combination");
    return *it;
}

}  // namespace eurosim::tournament

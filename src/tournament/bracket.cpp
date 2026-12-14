#include "eurosim/tournament/bracket.hpp"

#include "eurosim/core/match.hpp"
#include "eurosim/tournament/third_place.hpp"

#include <cassert>
#include <cstddef>

namespace eurosim::tournament {

namespace {

inline constexpr int kWinnerPlace = 0;
inline constexpr int kRunnerUpPlace = 1;

/// Column of ThirdPlaceAllocation::opponentsOf1B1C1E1F for a group winner facing a third.
int allocationColumn(int winnerGroup) {
    switch (core::groupLetter(winnerGroup)) {
    case 'B':
        return 0;
    case 'C':
        return 1;
    case 'E':
        return 2;
    case 'F':
        return 3;
    default:
        assert(false && "only winners of B, C, E and F play third-placed teams");
        return 0;
    }
}

core::TeamId thirdFromGroup(char group, const std::array<core::TeamId, 4>& qualifiedThirds,
                            std::span<const core::Team> teams) {
    for (const core::TeamId id : qualifiedThirds) {
        if (teams[static_cast<std::size_t>(id)].group == group) {
            return id;
        }
    }
    assert(false && "allocated third-placed team did not qualify");
    return 0;
}

core::TeamId groupPlace(const std::array<std::array<core::TeamId, 4>, 6>& standings, int group,
                        int place) {
    return standings[static_cast<std::size_t>(group)][static_cast<std::size_t>(place)];
}

}  // namespace

std::array<Fixture, 8>
roundOf16Fixtures(const std::array<std::array<core::TeamId, 4>, 6>& standings,
                  const std::array<core::TeamId, 4>& qualifiedThirds,
                  std::span<const core::Team> teams) {
    const ThirdPlaceAllocation& allocation = allocationFor(thirdPlaceKey(qualifiedThirds, teams));

    std::array<Fixture, 8> fixtures{};
    for (std::size_t i = 0; i < kRoundOf16.size(); ++i) {
        const RoundOf16Match& match = kRoundOf16[i];
        // Slot a is always a group winner or runner-up (see kRoundOf16).
        const int placeA = match.a.kind == SlotKind::Winner ? kWinnerPlace : kRunnerUpPlace;
        const core::TeamId teamA = groupPlace(standings, match.a.group, placeA);

        core::TeamId teamB = 0;
        switch (match.b.kind) {
        case SlotKind::Winner:
            teamB = groupPlace(standings, match.b.group, kWinnerPlace);
            break;
        case SlotKind::RunnerUp:
            teamB = groupPlace(standings, match.b.group, kRunnerUpPlace);
            break;
        case SlotKind::ThirdPlace: {
            const auto column = static_cast<std::size_t>(allocationColumn(match.a.group));
            teamB = thirdFromGroup(allocation.opponentsOf1B1C1E1F[column], qualifiedThirds, teams);
            break;
        }
        }
        fixtures[i] = Fixture{.matchNumber = match.matchNumber,
                              .stage = core::Stage::RoundOf16,
                              .teamA = teamA,
                              .teamB = teamB};
    }
    return fixtures;
}

Fixture feederFixture(const FeederMatch& feeder,
                      const std::map<int, core::TeamId>& winnersByMatch) {
    const auto winnerA = winnersByMatch.find(feeder.winnerOfA);
    const auto winnerB = winnersByMatch.find(feeder.winnerOfB);
    assert(winnerA != winnersByMatch.end() && winnerB != winnersByMatch.end());
    return Fixture{.matchNumber = feeder.matchNumber,
                   .stage = core::stageOfMatch(feeder.matchNumber),
                   .teamA = winnerA->second,
                   .teamB = winnerB->second};
}

}  // namespace eurosim::tournament

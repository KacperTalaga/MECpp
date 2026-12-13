#include "eurosim/testing/test_teams.hpp"

#include "eurosim/core/types.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

namespace eurosim::testing {

namespace {

inline constexpr double kTopElo = 2000.0;
inline constexpr double kEloStep = 10.0;

// UEFA EURO 2024 group draw order: A1 … A4, B1 … F4.
inline constexpr std::array<std::string_view, core::kTeamCount> kCodes{
    "GER", "SCO", "HUN", "SUI",  // A
    "ESP", "CRO", "ITA", "ALB",  // B
    "SVN", "DEN", "SRB", "ENG",  // C
    "POL", "NED", "AUT", "FRA",  // D
    "BEL", "SVK", "ROU", "UKR",  // E
    "TUR", "GEO", "POR", "CZE",  // F
};

inline constexpr std::string_view kHostCode = "GER";

}  // namespace

std::vector<core::Team> makeTestTeams() {
    std::vector<core::Team> teams;
    teams.reserve(core::kTeamCount);
    for (int i = 0; i < core::kTeamCount; ++i) {
        const std::string code(kCodes[static_cast<std::size_t>(i)]);
        teams.push_back(core::Team{
            .id = static_cast<core::TeamId>(i),
            .code = code,
            .name = code,
            .group = core::groupLetter(i / core::kTeamsPerGroup),
            .groupPosition = i % core::kTeamsPerGroup + 1,
            .elo = kTopElo - kEloStep * i,
            .isHost = code == kHostCode,
            .volatility = 0.0,
            .penaltySkill = 0.0,
        });
    }
    return teams;
}

}  // namespace eurosim::testing

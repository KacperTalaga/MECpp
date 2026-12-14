#include "eurosim/testing/test_teams.hpp"
#include "eurosim/tournament/euro24_format.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace tournament = eurosim::tournament;

namespace {

/// Team code at a given group index and draw position, as in makeTestTeams().
std::string codeAt(int group, int position) {
    static const auto teams = eurosim::testing::makeTestTeams();
    return teams[static_cast<std::size_t>(group * 4 + position - 1)].code;
}

}  // namespace

TEST_CASE("Group schedule covers every pair once in UEFA matchday pattern",
          "[tournament][format]") {
    for (int g = 0; g < 6; ++g) {
        std::set<std::pair<int, int>> pairs;
        for (const auto& f : tournament::kGroupFixtures) {
            if (f.group == g) {
                pairs.insert(std::minmax(f.positionA, f.positionB));
            }
        }
        REQUIRE(pairs.size() == 6);
    }
    for (const auto& f : tournament::kGroupFixtures) {
        const std::pair<int, int> p = std::minmax(f.positionA, f.positionB);
        if (f.matchday == 1) {
            REQUIRE((p == std::pair{1, 2} || p == std::pair{3, 4}));
        }
        if (f.matchday == 2) {
            REQUIRE((p == std::pair{1, 3} || p == std::pair{2, 4}));
        }
        if (f.matchday == 3) {
            REQUIRE((p == std::pair{1, 4} || p == std::pair{2, 3}));
        }
    }
}

TEST_CASE("Match numbers are 1-36 ascending and matchdays follow timeline cutoffs",
          "[tournament][format]") {
    for (int i = 0; i < 36; ++i) {
        const auto& f = tournament::kGroupFixtures[static_cast<std::size_t>(i)];
        REQUIRE(f.matchNumber == i + 1);
        // core::kTimelineCutoffs: MD1 = 1–12, MD2 = 13–24, MD3 = 25–36
        REQUIRE(f.matchday == (f.matchNumber - 1) / 12 + 1);
    }
    REQUIRE(tournament::kGroupFixtures[0].group == 0);  // match 1: GER–SCO
    REQUIRE(tournament::kGroupFixtures[0].positionA == 1);
    REQUIRE(tournament::kGroupFixtures[0].positionB == 2);
}

TEST_CASE("Group schedule matches the official UEFA EURO 2024 pairings", "[tournament][format]") {
    // Independent second transcription of the official schedule, by team code.
    const std::array<std::string_view, 36> expected{
        "GER-SCO", "HUN-SUI", "ESP-CRO", "ITA-ALB", "SRB-ENG", "SVN-DEN", "POL-NED", "AUT-FRA",
        "BEL-SVK", "ROU-UKR", "TUR-GEO", "POR-CZE", "SCO-SUI", "GER-HUN", "CRO-ALB", "ESP-ITA",
        "DEN-ENG", "SVN-SRB", "POL-AUT", "NED-FRA", "SVK-UKR", "BEL-ROU", "TUR-POR", "GEO-CZE",
        "SUI-GER", "SCO-HUN", "ALB-ESP", "CRO-ITA", "ENG-SVN", "DEN-SRB", "NED-AUT", "FRA-POL",
        "SVK-ROU", "UKR-BEL", "GEO-POR", "CZE-TUR"};
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto& f = tournament::kGroupFixtures[i];
        const std::string actual =
            codeAt(f.group, f.positionA) + "-" + codeAt(f.group, f.positionB);
        INFO("match " << f.matchNumber);
        REQUIRE(actual == expected[i]);
    }
}

TEST_CASE("All 15 third-place combinations respect allowed groups", "[tournament][format]") {
    const std::array<std::string_view, 4> allowed{"ADEF", "DEF", "ABCD", "ABC"};  // 1B, 1C, 1E, 1F
    std::set<std::string_view> keys;
    for (const auto& a : tournament::kThirdPlaceAllocations) {
        keys.insert(a.groups);
        REQUIRE(a.groups.size() == 4);
        REQUIRE(std::is_sorted(a.groups.begin(), a.groups.end()));
        std::string used;
        for (std::size_t i = 0; i < 4; ++i) {
            REQUIRE(allowed[i].find(a.opponentsOf1B1C1E1F[i]) != std::string_view::npos);
            REQUIRE(a.groups.find(a.opponentsOf1B1C1E1F[i]) != std::string_view::npos);
            used += a.opponentsOf1B1C1E1F[i];
        }
        std::sort(used.begin(), used.end());
        REQUIRE(used == a.groups);  // each qualified third used exactly once
    }
    REQUIRE(keys.size() == 15);
}

TEST_CASE("2024 third-place combination CDEF matches reality", "[tournament][format]") {
    // Real EURO 2024: 1B–3F (ESP–GEO), 1C–3E (ENG–SVK), 1E–3D (ROU–NED), 1F–3C (POR–SVN)
    const auto it = std::ranges::find(tournament::kThirdPlaceAllocations, std::string_view{"CDEF"},
                                      &tournament::ThirdPlaceAllocation::groups);
    REQUIRE(it != tournament::kThirdPlaceAllocations.end());
    REQUIRE(it->opponentsOf1B1C1E1F == std::array<char, 4>{'F', 'E', 'D', 'C'});
}

TEST_CASE("Round of 16 matches the official schedule", "[tournament][format]") {
    using tournament::SlotKind;
    REQUIRE(tournament::kRoundOf16[0].matchNumber == 37);  // 1A – 2C
    REQUIRE(tournament::kRoundOf16[0].a.kind == SlotKind::Winner);
    REQUIRE(tournament::kRoundOf16[0].a.group == 0);
    REQUIRE(tournament::kRoundOf16[0].b.kind == SlotKind::RunnerUp);
    REQUIRE(tournament::kRoundOf16[0].b.group == 2);
    int thirdPlaceSlots = 0;
    for (std::size_t i = 0; i < tournament::kRoundOf16.size(); ++i) {
        const auto& m = tournament::kRoundOf16[i];
        REQUIRE(m.matchNumber == 37 + static_cast<int>(i));
        REQUIRE(m.a.kind != SlotKind::ThirdPlace);
        if (m.b.kind == SlotKind::ThirdPlace) {
            ++thirdPlaceSlots;
            REQUIRE(m.a.kind == SlotKind::Winner);
        }
    }
    REQUIRE(thirdPlaceSlots == 4);
    // Third-placed teams play the winners of B (39), C (40), F (41), E (43).
    REQUIRE(tournament::kRoundOf16[2].a.group == 1);
    REQUIRE(tournament::kRoundOf16[3].a.group == 2);
    REQUIRE(tournament::kRoundOf16[4].a.group == 5);
    REQUIRE(tournament::kRoundOf16[6].a.group == 4);
}

TEST_CASE("Knockout tree matches the official schedule", "[tournament][format]") {
    // Official schedule: 45 W39–W37, 46 W41–W42, 47 W43–W44, 48 W40–W38.
    // Real 2024: 45 ESP–GER, 46 POR–FRA, 47 NED–TUR, 48 ENG–SUI.
    REQUIRE(tournament::kQuarterFinals[0].matchNumber == 45);
    REQUIRE(tournament::kQuarterFinals[0].winnerOfA == 39);
    REQUIRE(tournament::kQuarterFinals[0].winnerOfB == 37);
    REQUIRE(tournament::kQuarterFinals[1].winnerOfA == 41);
    REQUIRE(tournament::kQuarterFinals[1].winnerOfB == 42);
    REQUIRE(tournament::kQuarterFinals[2].matchNumber == 47);
    REQUIRE(tournament::kQuarterFinals[2].winnerOfA == 43);
    REQUIRE(tournament::kQuarterFinals[2].winnerOfB == 44);
    REQUIRE(tournament::kQuarterFinals[3].matchNumber == 48);
    REQUIRE(tournament::kQuarterFinals[3].winnerOfA == 40);
    REQUIRE(tournament::kQuarterFinals[3].winnerOfB == 38);
    REQUIRE(tournament::kSemiFinals[0].winnerOfA == 45);
    REQUIRE(tournament::kSemiFinals[0].winnerOfB == 46);
    REQUIRE(tournament::kSemiFinals[1].winnerOfA == 47);
    REQUIRE(tournament::kSemiFinals[1].winnerOfB == 48);
    REQUIRE(tournament::kFinal.matchNumber == 51);
    REQUIRE(tournament::kFinal.winnerOfA == 49);
    REQUIRE(tournament::kFinal.winnerOfB == 50);
}

TEST_CASE("Every knockout match is fed by each earlier match exactly once",
          "[tournament][format]") {
    std::multiset<int> feeders;
    for (const auto& m : tournament::kQuarterFinals) {
        feeders.insert({m.winnerOfA, m.winnerOfB});
    }
    for (const auto& m : tournament::kSemiFinals) {
        feeders.insert({m.winnerOfA, m.winnerOfB});
    }
    feeders.insert({tournament::kFinal.winnerOfA, tournament::kFinal.winnerOfB});
    for (int n = 37; n <= 50; ++n) {
        REQUIRE(feeders.count(n) == 1);
    }
    REQUIRE(feeders.size() == 14);
}

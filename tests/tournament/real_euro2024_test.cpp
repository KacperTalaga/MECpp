#include "eurosim/core/rng.hpp"
#include "eurosim/io/results_reader.hpp"
#include "eurosim/io/teams_reader.hpp"
#include "eurosim/model/elo_rating_updater.hpp"
#include "eurosim/model/model_params.hpp"
#include "eurosim/model/poisson_match_model.hpp"
#include "eurosim/tournament/euro24_tournament.hpp"
#include "eurosim/tournament/third_place.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

using namespace eurosim;

TEST_CASE("Real EURO 2024 results reproduce the real tournament", "[tournament][integration]") {
    const auto teams = io::readTeams(EUROSIM_DATA_DIR "/teams_euro2024.csv");
    const auto fixed =
        io::readResults(EUROSIM_DATA_DIR "/results_euro2024.csv", io::indexByCode(teams));
    REQUIRE(fixed.byMatchNumber.size() == 51);

    const model::PoissonMatchModel simulator{model::ModelParams{}};
    const model::EloRatingUpdater ratingUpdater{model::ModelParams{}};
    const tournament::Euro24Tournament tournament(teams, simulator, ratingUpdater);
    REQUIRE_NOTHROW(tournament.validate(fixed));

    core::Rng rng(1);
    const auto outcome = tournament.run(fixed, rng);
    const auto code = [&](core::TeamId id) { return teams[id].code; };

    // Real final group tables (UEFA). Group C: DEN above SVN via Elo instead of fair play
    // (see docs/analysis/tournament-format.md, section 7). Group E: four-way tie on 4 points.
    const std::array<std::array<std::string, 4>, 6> expectedTables{{
        {"GER", "SUI", "HUN", "SCO"},
        {"ESP", "ITA", "CRO", "ALB"},
        {"ENG", "DEN", "SVN", "SRB"},
        {"AUT", "FRA", "NED", "POL"},
        {"ROU", "BEL", "SVK", "UKR"},
        {"POR", "TUR", "GEO", "CZE"},
    }};
    for (std::size_t g = 0; g < expectedTables.size(); ++g) {
        for (std::size_t place = 0; place < 4; ++place) {
            INFO("group " << static_cast<char>('A' + g) << ", place " << place + 1);
            REQUIRE(code(outcome.groupStandings[g][place]) == expectedTables[g][place]);
        }
    }
    REQUIRE(tournament::thirdPlaceKey(outcome.qualifiedThirds, teams) == "CDEF");

    // Every match is the real one, in the orientation of the official schedule.
    const std::vector<std::pair<int, std::pair<std::string, std::string>>> knockout{
        {37, {"GER", "DEN"}}, {38, {"SUI", "ITA"}}, {39, {"ESP", "GEO"}}, {40, {"ENG", "SVK"}},
        {41, {"POR", "SVN"}}, {42, {"FRA", "BEL"}}, {43, {"ROU", "NED"}}, {44, {"AUT", "TUR"}},
        {45, {"ESP", "GER"}}, {46, {"POR", "FRA"}}, {47, {"NED", "TUR"}}, {48, {"ENG", "SUI"}},
        {49, {"ESP", "FRA"}}, {50, {"NED", "ENG"}}, {51, {"ESP", "ENG"}},
    };
    for (const auto& [matchNumber, pair] : knockout) {
        const auto& match = outcome.matches[static_cast<std::size_t>(matchNumber - 1)];
        INFO("match " << matchNumber);
        REQUIRE(match.matchNumber == matchNumber);
        REQUIRE(std::pair{code(match.teamA), code(match.teamB)} == pair);
    }

    REQUIRE(code(outcome.champion) == "ESP");
    REQUIRE(outcome.reached[io::indexByCode(teams).at("ENG")] == core::Stage::Final);
}

#include "eurosim/core/input_error.hpp"
#include "eurosim/model/model_params.hpp"

#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <map>
#include <string>

using namespace eurosim;

TEST_CASE("ModelParams defaults match the spec", "[model]") {
    const model::ModelParams p;
    REQUIRE(p.mu == 1.3);
    REQUIRE(p.beta == 0.88);
    REQUIRE(p.quarterBeta == 0.92);
    REQUIRE(p.hostBonus == 100.0);
    REQUIRE(p.eloK == 50.0);
    REQUIRE(p.penaltyBaseRate == 0.75);
    REQUIRE(p.penaltySkillWeight == 0.05);
    REQUIRE(p.dynamicElo);
}

TEST_CASE("ModelParams overrides known keys and rejects unknown ones", "[model]") {
    const auto p = model::ModelParams::fromConfig({{"mu", "1.5"},
                                                   {"dynamic_elo", "0"},
                                                   {"quarter_beta", "0.95"},
                                                   {"host_bonus", "80"},
                                                   {"elo_k", "40"},
                                                   {"penalty_base_rate", "0.7"},
                                                   {"penalty_skill_weight", "0.1"}});
    REQUIRE(p.mu == 1.5);
    REQUIRE_FALSE(p.dynamicElo);
    REQUIRE(p.quarterBeta == 0.95);
    REQUIRE(p.hostBonus == 80.0);
    REQUIRE(p.eloK == 40.0);
    REQUIRE(p.penaltyBaseRate == 0.7);
    REQUIRE(p.penaltySkillWeight == 0.1);
    REQUIRE(p.beta == 0.88);

    REQUIRE_THROWS_AS(model::ModelParams::fromConfig({{"muu", "1"}}), core::InputError);
    REQUIRE_THROWS_AS(model::ModelParams::fromConfig({{"mu", "abc"}}), core::InputError);
    REQUIRE_THROWS_AS(model::ModelParams::fromConfig({{"mu", "0"}}), core::InputError);
    REQUIRE_THROWS_AS(model::ModelParams::fromConfig({{"beta", "-1"}}), core::InputError);
    REQUIRE_THROWS_AS(model::ModelParams::fromConfig({{"dynamic_elo", "yes"}}), core::InputError);
    REQUIRE_THROWS_AS(model::ModelParams::fromConfig({{"penalty_base_rate", "1.2"}}),
                      core::InputError);
}

TEST_CASE("Repository model.ini gives the default parameters", "[model][data]") {
    // Minimal key = value reader: model tests must not depend on the io module.
    std::ifstream file(EUROSIM_DATA_DIR "/model.ini");
    REQUIRE(file);
    std::map<std::string, std::string> values;
    std::string line;
    while (std::getline(file, line)) {
        line = line.substr(0, line.find('#'));
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const auto trim = [](std::string s) {
            s.erase(0, s.find_first_not_of(" \t\r"));
            s.erase(s.find_last_not_of(" \t\r") + 1);
            return s;
        };
        values[trim(line.substr(0, eq))] = trim(line.substr(eq + 1));
    }
    const auto p = model::ModelParams::fromConfig(values);
    const model::ModelParams defaults;
    REQUIRE(p.beta == defaults.beta);
    REQUIRE(p.quarterBeta == defaults.quarterBeta);
    REQUIRE(p.mu == defaults.mu);
    REQUIRE(p.dynamicElo);
}

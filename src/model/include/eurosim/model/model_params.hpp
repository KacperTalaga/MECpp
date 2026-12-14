#pragma once

#include <map>
#include <string>

namespace eurosim::model {

/// Parameters of the match model, shoot-outs and dynamic Elo (design doc, sections 6.2–6.3).
/// Defaults are calibrated: with mu = 1.3 the Poisson model (beta) and the quarter-hour model
/// (quarterBeta) match the Elo expected score within about 0.01 for d = 0…400.
struct ModelParams {
    double mu = 1.3;                   ///< mean goals per team in an even match (90 minutes)
    double beta = 0.88;                ///< Elo-to-goals sensitivity of the Poisson model
    double quarterBeta = 0.92;         ///< Elo-to-goals sensitivity of the quarter-hour model
    double hostBonus = 100.0;          ///< Elo points added to the host nation
    double eloK = 50.0;                ///< K factor of the Elo update (continental finals)
    double penaltyBaseRate = 0.75;     ///< conversion rate of a penalty between average teams
    double penaltySkillWeight = 0.05;  ///< conversion change per unit of penaltySkill
    bool dynamicElo = true;            ///< update Elo after every match within a run

    /// Builds parameters from raw `key = value` configuration.
    /// Keys: mu, beta, quarter_beta, host_bonus, elo_k, penalty_base_rate,
    /// penalty_skill_weight, dynamic_elo (0/1). Missing keys keep their defaults.
    /// @throws core::InputError("config", 0, ...) for an unknown key or an invalid value
    [[nodiscard]] static ModelParams fromConfig(const std::map<std::string, std::string>& values);
};

}  // namespace eurosim::model

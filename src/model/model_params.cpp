#include "eurosim/model/model_params.hpp"

#include "eurosim/core/input_error.hpp"

#include <charconv>
#include <cmath>
#include <string_view>
#include <system_error>

namespace eurosim::model {

namespace {

inline constexpr const char* kConfigSource = "config";

[[noreturn]] void invalidValue(const std::string& key, const std::string& value,
                               const char* expected) {
    throw core::InputError(kConfigSource, 0,
                           "invalid value '" + value + "' for '" + key + "': expected " + expected);
}

double parsePositive(const std::string& key, const std::string& value, bool allowZero) {
    double result = 0.0;
    const char* end = value.data() + value.size();
    const auto [ptr, ec] = std::from_chars(value.data(), end, result);
    const bool ok = !value.empty() && ec == std::errc{} && ptr == end && std::isfinite(result) &&
                    (allowZero ? result >= 0.0 : result > 0.0);
    if (!ok) {
        invalidValue(key, value, allowZero ? "a non-negative number" : "a positive number");
    }
    return result;
}

}  // namespace

ModelParams ModelParams::fromConfig(const std::map<std::string, std::string>& values) {
    ModelParams params;
    for (const auto& [key, value] : values) {
        if (key == "mu") {
            params.mu = parsePositive(key, value, false);
        } else if (key == "beta") {
            params.beta = parsePositive(key, value, true);
        } else if (key == "quarter_beta") {
            params.quarterBeta = parsePositive(key, value, true);
        } else if (key == "host_bonus") {
            params.hostBonus = parsePositive(key, value, true);
        } else if (key == "elo_k") {
            params.eloK = parsePositive(key, value, true);
        } else if (key == "penalty_base_rate") {
            params.penaltyBaseRate = parsePositive(key, value, true);
            if (params.penaltyBaseRate > 1.0) {
                invalidValue(key, value, "a probability 0..1");
            }
        } else if (key == "penalty_skill_weight") {
            params.penaltySkillWeight = parsePositive(key, value, true);
        } else if (key == "dynamic_elo") {
            if (value != "0" && value != "1") {
                invalidValue(key, value, "0 or 1");
            }
            params.dynamicElo = value == "1";
        } else {
            throw core::InputError(kConfigSource, 0, "unknown key '" + key + "'");
        }
    }
    return params;
}

}  // namespace eurosim::model

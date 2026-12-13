#pragma once

#include "eurosim/core/team.hpp"
#include "eurosim/montecarlo/stats.hpp"

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>

namespace eurosim::report {

/// Run settings stored in report.json so a result can be reproduced.
struct ReportMetadata {
    std::uint64_t seed = 0;
    std::int64_t runs = 0;
    int threads = 0;
    std::string model;  ///< "poisson" or "quarter"
    bool dynamicElo = true;
    std::string version;  ///< program version
};

/// Writes the full report as JSON (creates the parent directory if needed):
/// {"metadata": {...}, "teams": [{"code", "name", "group", "elo",
///   "stages": {"r16", "qf", "sf", "final", "champion"}, "groupPositions": [p1, p2, p3, p4],
///   "advancedAsThird"}], "finals": [{"teamA", "teamB", "probability"}],
///  "roundOf16Opponents": {"<code>": [{"opponent", "probability"}]}}.
/// Probabilities are in [0, 1]; numbers do not depend on the global locale.
/// Teams must satisfy teams[i].id == i; stats must have runs() > 0.
/// @throws core::InputError if the file cannot be written
void writeJsonReport(const std::filesystem::path& file, const montecarlo::Stats& stats,
                     std::span<const core::Team> teams, const ReportMetadata& metadata);

}  // namespace eurosim::report

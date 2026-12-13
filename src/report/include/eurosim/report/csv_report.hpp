#pragma once

#include "eurosim/core/team.hpp"
#include "eurosim/montecarlo/stats.hpp"
#include "eurosim/montecarlo/timeline.hpp"

#include <filesystem>
#include <span>

namespace eurosim::report {

// Numbers are written with a dot and 6 decimals regardless of the global locale.
// Teams must satisfy teams[i].id == i; stats must have runs() > 0.

/// Creates dir if needed and writes stages.csv, group_positions.csv, finals.csv and
/// r16_opponents.csv.
/// @throws core::InputError if a file cannot be written
void writeCsvReports(const std::filesystem::path& dir, const montecarlo::Stats& stats,
                     std::span<const core::Team> teams);

/// Creates dir if needed and writes timeline.csv: one row per checkpoint and team.
/// @throws core::InputError if the file cannot be written
void writeTimelineCsv(const std::filesystem::path& dir,
                      std::span<const montecarlo::TimelinePoint> points,
                      std::span<const core::Team> teams);

}  // namespace eurosim::report

#pragma once

#include <ostream>

#include "cli.hpp"

namespace eurosim::app {

/// Program version stored in report.json.
inline constexpr const char* kVersion = "0.1.0";

/// Reads the input files, wires io, model, tournament, montecarlo and report together and
/// runs the simulation described by options.
///
/// - Missing seed: drawn once from std::random_device and printed as "seed: <n>".
/// - --static-elo turns dynamic Elo off (overrides dynamic_elo from --config).
/// - --single: one tournament with core::Rng(seed); prints every match.
/// - Otherwise: Monte Carlo summary and the most likely finals; --verbose adds group tables,
///   --team adds that team's round of 16 opponents.
/// - Files (CSV, report.json, timeline.csv) are written only when --out is given.
///
/// @return 0 on success, 2 after printing a core::InputError to err
int runApp(const CliOptions& options, std::ostream& out, std::ostream& err);

}  // namespace eurosim::app

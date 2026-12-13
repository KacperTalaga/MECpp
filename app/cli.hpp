#pragma once

#include <CLI/CLI.hpp>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace eurosim::app {

/// Command-line options of the eurosim program (spec 6.9).
struct CliOptions {
    std::filesystem::path teamsPath;                   ///< --teams (required)
    std::int64_t runs = 100000;                        ///< --runs, >= 1
    int threads = 0;                                   ///< --threads, 0 = all hardware threads
    std::optional<std::uint64_t> seed;                 ///< --seed; drawn at random when missing
    std::string model = "poisson";                     ///< --model poisson|quarter
    std::optional<std::filesystem::path> configPath;   ///< --config model.ini
    std::optional<std::filesystem::path> resultsPath;  ///< --results with fixed matches
    std::optional<std::filesystem::path> outDir;       ///< --out directory for CSV/JSON files
    bool timeline = false;                             ///< --timeline
    bool staticElo = false;                            ///< --static-elo
    bool single = false;                               ///< --single: one tournament, all matches
    bool verbose = false;                              ///< --verbose
    std::optional<std::string> team;                   ///< --team CODE: round of 16 opponents
};

/// Registers all options on app, writing parsed values into options.
/// Validation: model in {poisson, quarter}, runs >= 1, threads >= 0, --teams required.
/// options must outlive app.
void configureCli(CLI::App& app, CliOptions& options);

}  // namespace eurosim::app

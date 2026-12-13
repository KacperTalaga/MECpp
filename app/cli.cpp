#include "cli.hpp"

#include <cstdint>
#include <limits>

namespace eurosim::app {

void configureCli(CLI::App& app, CliOptions& options) {
    app.add_option("--teams", options.teamsPath, "CSV file with the teams")->required();
    app.add_option("--runs", options.runs, "Number of simulated tournaments")
        ->capture_default_str()
        ->check(CLI::Range(std::int64_t{1}, std::numeric_limits<std::int64_t>::max()));
    app.add_option("--threads", options.threads, "Worker threads (0 = all hardware threads)")
        ->capture_default_str()
        ->check(CLI::NonNegativeNumber);
    app.add_option("--seed", options.seed, "Random seed (random when omitted)");
    app.add_option("--model", options.model, "Match model")
        ->capture_default_str()
        ->check(CLI::IsMember({"poisson", "quarter"}));
    app.add_option("--config", options.configPath, "Model parameters (INI file)");
    app.add_option("--results", options.resultsPath, "CSV file with fixed match results");
    app.add_option("--out", options.outDir, "Directory for CSV and JSON reports");
    app.add_option("--team", options.team, "Team code for the round of 16 opponents table");
    app.add_flag("--timeline", options.timeline, "Odds timeline for the fixed results");
    app.add_flag("--static-elo", options.staticElo, "Do not update Elo during a tournament");
    app.add_flag("--single", options.single, "Simulate one tournament and print every match");
    app.add_flag("--verbose", options.verbose, "Print more details");
}

}  // namespace eurosim::app

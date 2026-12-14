#include "app.hpp"

#include "eurosim/core/input_error.hpp"
#include "eurosim/core/interfaces.hpp"
#include "eurosim/core/rng.hpp"
#include "eurosim/core/team.hpp"
#include "eurosim/io/config_reader.hpp"
#include "eurosim/io/results_reader.hpp"
#include "eurosim/io/teams_reader.hpp"
#include "eurosim/model/elo_rating_updater.hpp"
#include "eurosim/model/model_params.hpp"
#include "eurosim/model/poisson_match_model.hpp"
#include "eurosim/model/quarter_hour_match_model.hpp"
#include "eurosim/montecarlo/runner.hpp"
#include "eurosim/montecarlo/stats.hpp"
#include "eurosim/montecarlo/timeline.hpp"
#include "eurosim/report/console_report.hpp"
#include "eurosim/report/csv_report.hpp"
#include "eurosim/report/json_report.hpp"
#include "eurosim/tournament/euro24_tournament.hpp"

#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace eurosim::app {

namespace {

/// The only allowed use of std::random_device (AGENTS.md 4.5): the user gave no seed.
std::uint64_t randomSeed() {
    std::random_device device;
    const auto high = static_cast<std::uint64_t>(device());
    const auto low = static_cast<std::uint64_t>(device());
    return (high << 32U) ^ low;
}

model::ModelParams loadParams(const CliOptions& options) {
    model::ModelParams params;
    if (options.configPath) {
        params = model::ModelParams::fromConfig(io::readConfig(*options.configPath));
    }
    if (options.staticElo) {
        params.dynamicElo = false;
    }
    return params;
}

std::unique_ptr<core::IMatchSimulator> makeSimulator(const std::string& name,
                                                     const model::ModelParams& params) {
    if (name == "quarter") {
        return std::make_unique<model::QuarterHourMatchModel>(params);
    }
    return std::make_unique<model::PoissonMatchModel>(params);
}

std::optional<core::TeamId> findTeam(const CliOptions& options,
                                     const std::map<std::string, core::TeamId>& index) {
    if (!options.team) {
        return std::nullopt;
    }
    const auto it = index.find(*options.team);
    if (it == index.end()) {
        throw core::InputError("--team", 0, "unknown team code '" + *options.team + "'");
    }
    return it->second;
}

/// Thread count the runner actually uses, for report.json.
int effectiveThreads(int requested) {
    if (requested > 0) {
        return requested;
    }
    return std::max(1, static_cast<int>(std::thread::hardware_concurrency()));
}

int runAppOrThrow(const CliOptions& options, std::ostream& out, std::ostream& err) {
    const std::vector<core::Team> teams = io::readTeams(options.teamsPath);
    const auto index = io::indexByCode(teams);
    const model::ModelParams params = loadParams(options);
    const core::FixedResults fixed =
        options.resultsPath ? io::readResults(*options.resultsPath, index) : core::FixedResults{};
    const std::optional<core::TeamId> team = findTeam(options, index);

    std::uint64_t seed = 0;
    if (options.seed) {
        seed = *options.seed;
    } else {
        seed = randomSeed();
        out << "seed: " << seed << '\n';
    }

    const auto simulator = makeSimulator(options.model, params);
    const model::EloRatingUpdater ratingUpdater(params);
    const tournament::Euro24Tournament tournament(teams, *simulator, ratingUpdater);

    if (options.single) {
        tournament.validate(fixed);
        core::Rng rng(seed);
        const core::TournamentOutcome outcome = tournament.run(fixed, rng);
        report::printSingleTournament(out, outcome, teams);
        return 0;
    }

    const montecarlo::Runner runner(
        tournament,
        montecarlo::RunnerOptions{.runs = options.runs, .threads = options.threads, .seed = seed});

    std::vector<montecarlo::TimelinePoint> timeline;
    if (options.timeline) {
        if (!options.outDir) {
            err << "note: --timeline is written to timeline.csv only together with --out\n";
        } else {
            timeline = montecarlo::runTimeline(runner, fixed);
        }
    }
    // The last checkpoint already covers every fixed result when the timeline is complete.
    const bool timelineCoversAll =
        !timeline.empty() &&
        montecarlo::resultsUpTo(fixed, timeline.back().checkpoint.lastMatchNumber)
                .byMatchNumber.size() == fixed.byMatchNumber.size();
    const montecarlo::Stats stats = timelineCoversAll ? timeline.back().stats : runner.run(fixed);

    report::printSummary(out, stats, teams);
    if (options.verbose) {
        report::printGroups(out, stats, teams);
    }
    report::printTopFinals(out, stats, teams);
    if (team) {
        report::printRoundOf16Opponents(out, stats, teams, *team);
    }

    if (options.outDir) {
        report::writeCsvReports(*options.outDir, stats, teams);
        report::writeJsonReport(*options.outDir / "report.json", stats, teams,
                                report::ReportMetadata{.seed = seed,
                                                       .runs = options.runs,
                                                       .threads = effectiveThreads(options.threads),
                                                       .model = options.model,
                                                       .dynamicElo = params.dynamicElo,
                                                       .version = kVersion});
        if (!timeline.empty()) {
            report::writeTimelineCsv(*options.outDir, timeline, teams);
        }
        out << "reports written to " << options.outDir->string() << '\n';
    }
    return 0;
}

}  // namespace

int runApp(const CliOptions& options, std::ostream& out, std::ostream& err) {
    try {
        return runAppOrThrow(options, out, err);
    } catch (const core::InputError& error) {
        err << "error: " << error.what() << '\n';
        return 2;
    }
}

}  // namespace eurosim::app

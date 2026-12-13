#include "eurosim/report/json_report.hpp"

#include "eurosim/core/input_error.hpp"
#include "eurosim/core/types.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

namespace eurosim::report {

namespace {

inline constexpr int kJsonIndent = 2;

[[nodiscard]] const core::Team& teamById(std::span<const core::Team> teams, core::TeamId id) {
    assert(id < teams.size() && teams[id].id == id);
    return teams[id];
}

[[nodiscard]] double probability(std::int64_t count, const montecarlo::Stats& stats) {
    assert(stats.runs() > 0);
    return static_cast<double>(count) / static_cast<double>(stats.runs());
}

[[nodiscard]] nlohmann::json teamJson(const core::Team& team, const montecarlo::Stats& stats) {
    nlohmann::json positions = nlohmann::json::array();
    for (int place = 1; place <= core::kTeamsPerGroup; ++place) {
        positions.push_back(probability(stats.groupPositionCount(team.id, place), stats));
    }
    return {
        {"code", team.code},
        {"name", team.name},
        {"group", std::string(1, team.group)},
        {"elo", team.elo},
        {"stages",
         {{"r16", probability(stats.reachedCount(team.id, core::Stage::RoundOf16), stats)},
          {"qf", probability(stats.reachedCount(team.id, core::Stage::QuarterFinal), stats)},
          {"sf", probability(stats.reachedCount(team.id, core::Stage::SemiFinal), stats)},
          {"final", probability(stats.reachedCount(team.id, core::Stage::Final), stats)},
          {"champion", probability(stats.championCount(team.id), stats)}}},
        {"groupPositions", std::move(positions)},
        {"advancedAsThird", probability(stats.advancedAsThirdCount(team.id), stats)},
    };
}

[[nodiscard]] nlohmann::json finalsJson(const montecarlo::Stats& stats,
                                        std::span<const core::Team> teams) {
    std::vector<std::pair<montecarlo::Stats::FinalPair, std::int64_t>> finals(
        stats.finals().begin(), stats.finals().end());
    std::ranges::stable_sort(finals, std::ranges::greater{},
                             [](const auto& f) { return f.second; });

    nlohmann::json result = nlohmann::json::array();
    for (const auto& [pair, count] : finals) {
        result.push_back({{"teamA", teamById(teams, pair.first).code},
                          {"teamB", teamById(teams, pair.second).code},
                          {"probability", probability(count, stats)}});
    }
    return result;
}

[[nodiscard]] nlohmann::json roundOf16Json(const montecarlo::Stats& stats,
                                           std::span<const core::Team> teams) {
    nlohmann::json result = nlohmann::json::object();
    for (const auto& team : teams) {
        std::vector<std::pair<core::TeamId, std::int64_t>> opponents;
        for (const auto& opponent : teams) {
            if (const auto count = stats.roundOf16OpponentCount(team.id, opponent.id); count > 0) {
                opponents.emplace_back(opponent.id, count);
            }
        }
        std::ranges::stable_sort(opponents, std::ranges::greater{},
                                 [](const auto& o) { return o.second; });
        nlohmann::json list = nlohmann::json::array();
        for (const auto& [opponent, count] : opponents) {
            list.push_back({{"opponent", teamById(teams, opponent).code},
                            {"probability", probability(count, stats)}});
        }
        result[team.code] = std::move(list);
    }
    return result;
}

}  // namespace

void writeJsonReport(const std::filesystem::path& file, const montecarlo::Stats& stats,
                     std::span<const core::Team> teams, const ReportMetadata& metadata) {
    nlohmann::json teamsJson = nlohmann::json::array();
    for (const auto& team : teams) {
        teamsJson.push_back(teamJson(team, stats));
    }

    // nlohmann::json formats numbers itself, independently of the global locale.
    const nlohmann::json report{
        {"metadata",
         {{"seed", metadata.seed},
          {"runs", metadata.runs},
          {"threads", metadata.threads},
          {"model", metadata.model},
          {"dynamicElo", metadata.dynamicElo},
          {"version", metadata.version}}},
        {"teams", std::move(teamsJson)},
        {"finals", finalsJson(stats, teams)},
        {"roundOf16Opponents", roundOf16Json(stats, teams)},
    };

    if (file.has_parent_path()) {
        std::filesystem::create_directories(file.parent_path());
    }
    std::ofstream out(file, std::ios::binary);
    if (!out) {
        throw core::InputError(file.string(), 0, "cannot open file for writing");
    }
    out << report.dump(kJsonIndent) << '\n';
    out.close();
    if (!out) {
        throw core::InputError(file.string(), 0, "cannot write file");
    }
}

}  // namespace eurosim::report

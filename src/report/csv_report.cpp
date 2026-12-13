#include "eurosim/report/csv_report.hpp"

#include "eurosim/core/input_error.hpp"
#include "eurosim/core/types.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <locale>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "number_format.hpp"

namespace eurosim::report {

namespace {

using detail::formatFixed;
using detail::formatInteger;
using detail::formatShortest;

[[nodiscard]] const core::Team& teamById(std::span<const core::Team> teams, core::TeamId id) {
    assert(id < teams.size() && teams[id].id == id);
    return teams[id];
}

[[nodiscard]] std::string probability(std::int64_t count, const montecarlo::Stats& stats) {
    assert(stats.runs() > 0);
    return formatFixed(static_cast<double>(count) / static_cast<double>(stats.runs()));
}

/// RFC 4180 quoting for free-text fields.
[[nodiscard]] std::string csvField(std::string_view text) {
    if (text.find_first_of(",\"\r\n") == std::string_view::npos) {
        return std::string(text);
    }
    std::string quoted = "\"";
    for (const char c : text) {
        if (c == '"') {
            quoted += '"';
        }
        quoted += c;
    }
    quoted += '"';
    return quoted;
}

/// Output file with LF line endings and the classic locale, created together with its directory.
class CsvFile {
public:
    CsvFile(const std::filesystem::path& dir, std::string_view name) : path_(dir / name) {
        std::filesystem::create_directories(dir);
        out_.open(path_, std::ios::binary);
        if (!out_) {
            throw core::InputError(path_.string(), 0, "cannot open file for writing");
        }
        out_.imbue(std::locale::classic());
    }

    void row(std::initializer_list<std::string_view> fields) {
        bool first = true;
        for (const auto field : fields) {
            if (!first) {
                out_ << ',';
            }
            out_ << field;
            first = false;
        }
        out_ << '\n';
    }

    ~CsvFile() = default;
    CsvFile(const CsvFile&) = delete;
    CsvFile& operator=(const CsvFile&) = delete;

    void close() {
        out_.close();
        if (!out_) {
            throw core::InputError(path_.string(), 0, "cannot write file");
        }
    }

private:
    std::filesystem::path path_;
    std::ofstream out_;
};

void writeStages(const std::filesystem::path& dir, const montecarlo::Stats& stats,
                 std::span<const core::Team> teams) {
    CsvFile file(dir, "stages.csv");
    file.row({"code", "name", "group", "elo", "p_r16", "p_qf", "p_sf", "p_final", "p_champion",
              "p_champion_ci_low", "p_champion_ci_high"});
    for (const auto& team : teams) {
        const auto win = montecarlo::estimate(stats.championCount(team.id), stats.runs());
        file.row({csvField(team.code), csvField(team.name), std::string(1, team.group),
                  formatShortest(team.elo),
                  probability(stats.reachedCount(team.id, core::Stage::RoundOf16), stats),
                  probability(stats.reachedCount(team.id, core::Stage::QuarterFinal), stats),
                  probability(stats.reachedCount(team.id, core::Stage::SemiFinal), stats),
                  probability(stats.reachedCount(team.id, core::Stage::Final), stats),
                  formatFixed(win.p), formatFixed(win.ciLow), formatFixed(win.ciHigh)});
    }
    file.close();
}

void writeGroupPositions(const std::filesystem::path& dir, const montecarlo::Stats& stats,
                         std::span<const core::Team> teams) {
    CsvFile file(dir, "group_positions.csv");
    file.row({"code", "group", "p_1", "p_2", "p_3", "p_4", "p_advance_as_third"});
    for (const auto& team : teams) {
        file.row({csvField(team.code), std::string(1, team.group),
                  probability(stats.groupPositionCount(team.id, 1), stats),
                  probability(stats.groupPositionCount(team.id, 2), stats),
                  probability(stats.groupPositionCount(team.id, 3), stats),
                  probability(stats.groupPositionCount(team.id, 4), stats),
                  probability(stats.advancedAsThirdCount(team.id), stats)});
    }
    file.close();
}

void writeFinals(const std::filesystem::path& dir, const montecarlo::Stats& stats,
                 std::span<const core::Team> teams) {
    std::vector<std::pair<montecarlo::Stats::FinalPair, std::int64_t>> finals(
        stats.finals().begin(), stats.finals().end());
    std::ranges::stable_sort(finals, std::ranges::greater{},
                             [](const auto& f) { return f.second; });

    CsvFile file(dir, "finals.csv");
    file.row({"team_a", "team_b", "count", "probability"});
    for (const auto& [pair, count] : finals) {
        file.row({csvField(teamById(teams, pair.first).code),
                  csvField(teamById(teams, pair.second).code), formatInteger(count),
                  probability(count, stats)});
    }
    file.close();
}

void writeRoundOf16Opponents(const std::filesystem::path& dir, const montecarlo::Stats& stats,
                             std::span<const core::Team> teams) {
    CsvFile file(dir, "r16_opponents.csv");
    file.row({"team", "opponent", "count", "probability"});
    for (const auto& team : teams) {
        std::vector<std::pair<core::TeamId, std::int64_t>> opponents;
        for (const auto& opponent : teams) {
            if (const auto count = stats.roundOf16OpponentCount(team.id, opponent.id); count > 0) {
                opponents.emplace_back(opponent.id, count);
            }
        }
        std::ranges::stable_sort(opponents, std::ranges::greater{},
                                 [](const auto& o) { return o.second; });
        for (const auto& [opponent, count] : opponents) {
            file.row({csvField(team.code), csvField(teamById(teams, opponent).code),
                      formatInteger(count), probability(count, stats)});
        }
    }
    file.close();
}

}  // namespace

void writeCsvReports(const std::filesystem::path& dir, const montecarlo::Stats& stats,
                     std::span<const core::Team> teams) {
    writeStages(dir, stats, teams);
    writeGroupPositions(dir, stats, teams);
    writeFinals(dir, stats, teams);
    writeRoundOf16Opponents(dir, stats, teams);
}

void writeTimelineCsv(const std::filesystem::path& dir,
                      std::span<const montecarlo::TimelinePoint> points,
                      std::span<const core::Team> teams) {
    CsvFile file(dir, "timeline.csv");
    file.row({"checkpoint", "code", "p_r16", "p_champion"});
    for (const auto& point : points) {
        for (const auto& team : teams) {
            file.row({csvField(point.checkpoint.label), csvField(team.code),
                      probability(point.stats.reachedCount(team.id, core::Stage::RoundOf16),
                                  point.stats),
                      probability(point.stats.championCount(team.id), point.stats)});
        }
    }
    file.close();
}

}  // namespace eurosim::report

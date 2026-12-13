#include "eurosim/montecarlo/runner.hpp"
#include "eurosim/montecarlo/timeline.hpp"
#include "eurosim/report/csv_report.hpp"
#include "eurosim/testing/fake_tournament.hpp"
#include "eurosim/testing/test_teams.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <charconv>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <locale>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

using namespace eurosim;
namespace fs = std::filesystem;

namespace {

montecarlo::Stats makeStats(const std::vector<core::Team>& teams) {
    const testing::FakeTournament t(teams);
    return montecarlo::Runner(t, {.runs = 2000, .threads = 2, .seed = 13}).run({});
}

fs::path freshTempDir(const std::string& name) {
    const fs::path dir = fs::temp_directory_path() / "eurosim-tests" / name;
    fs::remove_all(dir);
    return dir;
}

std::vector<std::string> readLines(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    std::vector<std::string> lines;
    for (std::string line; std::getline(in, line);) {
        lines.push_back(line);
    }
    return lines;
}

std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields;
    std::istringstream in(line);
    for (std::string field; std::getline(in, field, ',');) {
        fields.push_back(field);
    }
    return fields;
}

bool parsesAsNumber(const std::string& text) {
    double value = 0.0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return error == std::errc{} && end == text.data() + text.size();
}

double sumColumn(const fs::path& file, const std::string& column) {
    const auto lines = readLines(file);
    const auto header = splitFields(lines.at(0));
    std::size_t index = 0;
    while (header.at(index) != column) {
        ++index;
    }
    double sum = 0.0;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        const auto field = splitFields(lines[i]).at(index);
        double value = 0.0;
        std::from_chars(field.data(), field.data() + field.size(), value);
        sum += value;
    }
    return sum;
}

// Decimal comma and digit grouping, like the Polish locale, available on every platform.
struct CommaDecimal final : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
    char do_thousands_sep() const override { return ' '; }
    std::string do_grouping() const override { return "\3"; }
};

class GlobalLocaleGuard {
public:
    explicit GlobalLocaleGuard(const std::locale& locale)
        : previous_(std::locale::global(locale)) {}
    ~GlobalLocaleGuard() { std::locale::global(previous_); }
    GlobalLocaleGuard(const GlobalLocaleGuard&) = delete;
    GlobalLocaleGuard& operator=(const GlobalLocaleGuard&) = delete;

private:
    std::locale previous_;
};

}  // namespace

TEST_CASE("CSV reports are written with exact headers", "[report][csv]") {
    const auto teams = testing::makeTestTeams();
    const auto stats = makeStats(teams);
    const auto dir = freshTempDir("csv-headers") / "nested" / "out";  // does not exist yet
    report::writeCsvReports(dir, stats, teams);

    REQUIRE(readLines(dir / "stages.csv").at(0) ==
            "code,name,group,elo,p_r16,p_qf,p_sf,p_final,p_champion,p_champion_ci_low,"
            "p_champion_ci_high");
    REQUIRE(readLines(dir / "stages.csv").size() == 25);
    REQUIRE_THAT(sumColumn(dir / "stages.csv", "p_champion"),
                 Catch::Matchers::WithinAbs(1.0, 1e-5));

    REQUIRE(readLines(dir / "group_positions.csv").at(0) ==
            "code,group,p_1,p_2,p_3,p_4,p_advance_as_third");
    REQUIRE(readLines(dir / "group_positions.csv").size() == 25);
    REQUIRE_THAT(sumColumn(dir / "group_positions.csv", "p_1"),
                 Catch::Matchers::WithinAbs(6.0, 1e-5));

    REQUIRE(readLines(dir / "finals.csv").at(0) == "team_a,team_b,count,probability");
    REQUIRE_THAT(sumColumn(dir / "finals.csv", "probability"),
                 Catch::Matchers::WithinAbs(1.0, 1e-5));

    REQUIRE(readLines(dir / "r16_opponents.csv").at(0) == "team,opponent,count,probability");
    REQUIRE_THAT(sumColumn(dir / "r16_opponents.csv", "probability"),
                 Catch::Matchers::WithinAbs(16.0, 1e-4));
}

TEST_CASE("Finals CSV is sorted by count", "[report][csv]") {
    const auto teams = testing::makeTestTeams();
    const auto stats = makeStats(teams);
    const auto dir = freshTempDir("csv-finals");
    report::writeCsvReports(dir, stats, teams);
    const auto lines = readLines(dir / "finals.csv");
    REQUIRE(lines.size() == stats.finals().size() + 1);
    for (std::size_t i = 2; i < lines.size(); ++i) {
        REQUIRE(std::stoll(splitFields(lines[i - 1]).at(2)) >=
                std::stoll(splitFields(lines[i]).at(2)));
    }
}

TEST_CASE("CSV numbers use a dot regardless of the global locale", "[report][csv]") {
    const auto teams = testing::makeTestTeams();
    const auto stats = makeStats(teams);
    const auto dir = freshTempDir("csv-locale");
    {
        // std::locale takes ownership of the facet (reference counted).
        const GlobalLocaleGuard guard(std::locale(std::locale::classic(), new CommaDecimal));
        report::writeCsvReports(dir, stats, teams);
    }
    for (const auto* name : {"stages.csv", "group_positions.csv", "finals.csv"}) {
        const auto lines = readLines(dir / name);
        const auto columns = splitFields(lines.at(0)).size();
        for (std::size_t i = 1; i < lines.size(); ++i) {
            const auto fields = splitFields(lines[i]);
            REQUIRE(fields.size() == columns);
            REQUIRE(parsesAsNumber(fields.back()));
        }
    }
    REQUIRE(readLines(dir / "stages.csv").at(1).find('.') != std::string::npos);
}

TEST_CASE("Timeline CSV has one row per team per checkpoint", "[report][csv]") {
    const auto teams = testing::makeTestTeams();
    const auto stats = makeStats(teams);
    const std::vector<montecarlo::TimelinePoint> points{
        {.checkpoint = {.label = "start", .lastMatchNumber = 0}, .stats = stats},
        {.checkpoint = {.label = "MD1", .lastMatchNumber = 12}, .stats = stats},
        {.checkpoint = {.label = "MD2", .lastMatchNumber = 24}, .stats = stats},
    };
    const auto dir = freshTempDir("csv-timeline");
    report::writeTimelineCsv(dir, points, teams);
    const auto lines = readLines(dir / "timeline.csv");
    REQUIRE(lines.at(0) == "checkpoint,code,p_r16,p_champion");
    REQUIRE(lines.size() == 1 + 3 * 24);
    REQUIRE(lines.at(1).starts_with("start,GER,"));
    REQUIRE(lines.back().starts_with("MD2,CZE,"));
}

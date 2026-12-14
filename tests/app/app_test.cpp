#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "app.hpp"
#include "cli.hpp"

using namespace eurosim;
using Catch::Matchers::ContainsSubstring;
namespace fs = std::filesystem;

namespace {

const fs::path kTeamsPath = fs::path(EUROSIM_DATA_DIR) / "teams_euro2024.csv";
const fs::path kResultsPath = fs::path(EUROSIM_DATA_DIR) / "results_euro2024.csv";

fs::path freshTempDir(const std::string& name) {
    const fs::path dir = fs::temp_directory_path() / "eurosim-tests" / name;
    fs::remove_all(dir);
    fs::create_directories(dir);
    return dir;
}

struct AppRun {
    int code = 0;
    std::string out;
    std::string err;
};

AppRun run(const app::CliOptions& options) {
    std::ostringstream out;
    std::ostringstream err;
    const int code = app::runApp(options, out, err);
    return {code, out.str(), err.str()};
}

app::CliOptions baseOptions(std::int64_t runs) {
    app::CliOptions options;
    options.teamsPath = kTeamsPath;
    options.runs = runs;
    options.threads = 2;
    options.seed = 1;
    return options;
}

std::size_t countLines(const fs::path& file) {
    std::ifstream in(file);
    std::size_t lines = 0;
    for (std::string line; std::getline(in, line);) {
        ++lines;
    }
    return lines;
}

}  // namespace

TEST_CASE("Same seed gives identical console output", "[app][integration][determinism]") {
    const auto first = run(baseOptions(2000));
    auto options = baseOptions(2000);
    options.threads = 4;
    const auto second = run(options);
    REQUIRE(first.code == 0);
    REQUIRE(second.code == 0);
    REQUIRE(first.out == second.out);
    REQUIRE_THAT(first.out, ContainsSubstring("ESP"));
    REQUIRE_THAT(first.out, ContainsSubstring("Most likely finals"));
}

TEST_CASE("Missing seed is drawn and printed", "[app]") {
    auto options = baseOptions(100);
    options.seed.reset();
    const auto result = run(options);
    REQUIRE(result.code == 0);
    REQUIRE(result.out.starts_with("seed: "));
}

TEST_CASE("Full real results make Spain champion with certainty", "[app][integration]") {
    auto options = baseOptions(500);
    options.resultsPath = kResultsPath;
    const auto result = run(options);
    REQUIRE(result.code == 0);
    // The champion's row ends with the WIN column and its interval: "100.0  [100.0, 100.0]".
    const auto row = result.out.find("\nESP ");
    REQUIRE(row != std::string::npos);
    const auto rowEnd = result.out.find('\n', row + 1);
    REQUIRE_THAT(result.out.substr(row, rowEnd - row), ContainsSubstring("100.0  [100.0, 100.0]"));
}

TEST_CASE("Timeline with all results writes seven checkpoints", "[app][integration]") {
    const auto dir = freshTempDir("app-timeline");
    auto options = baseOptions(200);
    options.resultsPath = kResultsPath;
    options.timeline = true;
    options.outDir = dir / "out" / "nested";  // does not exist yet
    const auto result = run(options);
    REQUIRE(result.code == 0);
    REQUIRE(countLines(*options.outDir / "timeline.csv") == 1 + 7 * 24);
    REQUIRE(fs::exists(*options.outDir / "stages.csv"));
    REQUIRE(fs::exists(*options.outDir / "report.json"));
}

TEST_CASE("Missing teams file exits with code 2", "[app]") {
    auto options = baseOptions(10);
    options.teamsPath = "nope.csv";
    const auto result = run(options);
    REQUIRE(result.code == 2);
    REQUIRE_THAT(result.err, ContainsSubstring("nope.csv"));
    REQUIRE_THAT(result.err, ContainsSubstring("cannot open"));
}

TEST_CASE("Unknown --team code exits with code 2", "[app]") {
    auto options = baseOptions(10);
    options.team = "XYZ";
    const auto result = run(options);
    REQUIRE(result.code == 2);
    REQUIRE_THAT(result.err, ContainsSubstring("XYZ"));
}

TEST_CASE("Team option prints round of 16 opponents", "[app][integration]") {
    auto options = baseOptions(500);
    options.team = "POL";
    const auto result = run(options);
    REQUIRE(result.code == 0);
    REQUIRE_THAT(result.out, ContainsSubstring("round of 16 opponents of POL"));
}

TEST_CASE("Single tournament mode prints the final", "[app][integration]") {
    auto options = baseOptions(1);
    options.single = true;
    options.seed = 3;
    options.model = "quarter";
    const auto result = run(options);
    REQUIRE(result.code == 0);
    REQUIRE_THAT(result.out, ContainsSubstring("M51"));
}

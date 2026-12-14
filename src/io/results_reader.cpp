#include "eurosim/io/results_reader.hpp"

#include "eurosim/core/input_error.hpp"
#include "eurosim/core/match.hpp"

#include <cstddef>
#include <fstream>
#include <string_view>

#include "csv.hpp"

namespace eurosim::io {

namespace {

inline constexpr std::string_view kResultsHeader =
    "match,teamA,teamB,goalsA,goalsB,extra_time,pen_a,pen_b";
inline constexpr std::size_t kResultsColumnCount = 8;

enum Column : std::size_t { Match, TeamA, TeamB, GoalsA, GoalsB, ExtraTime, PenA, PenB };

class RowParser {
public:
    RowParser(const std::string& sourceName, int line) : sourceName_(sourceName), line_(line) {}

    [[noreturn]] void fail(const std::string& message) const {
        throw core::InputError(sourceName_, line_, message);
    }

    [[nodiscard]] int count(const std::string& field, const char* column) const {
        const auto value = detail::parseInt(field);
        if (!value || *value < 0) {
            fail(std::string("invalid ") + column + " '" + field +
                 "': expected a non-negative integer");
        }
        return *value;
    }

    [[nodiscard]] core::TeamId team(const std::string& code,
                                    const std::map<std::string, core::TeamId>& index) const {
        const auto it = index.find(code);
        if (it == index.end()) {
            fail("unknown team '" + code + "'");
        }
        return it->second;
    }

private:
    const std::string& sourceName_;
    int line_;
};

core::MatchResult parseResultRow(const std::vector<std::string>& fields, const RowParser& row,
                                 const std::map<std::string, core::TeamId>& index) {
    if (fields.size() != kResultsColumnCount) {
        row.fail("expected " + std::to_string(kResultsColumnCount) + " columns, got " +
                 std::to_string(fields.size()));
    }
    core::MatchResult result;

    const auto match = detail::parseInt(fields[Match]);
    if (!match || *match < 1 || *match > core::kMatchCount) {
        row.fail("invalid match number '" + fields[Match] + "': expected 1-51");
    }
    result.matchNumber = *match;
    result.stage = core::stageOfMatch(*match);

    result.teamA = row.team(fields[TeamA], index);
    result.teamB = row.team(fields[TeamB], index);
    if (result.teamA == result.teamB) {
        row.fail("same team '" + fields[TeamA] + "' on both sides");
    }

    result.goalsA = row.count(fields[GoalsA], "goals");
    result.goalsB = row.count(fields[GoalsB], "goals");

    const auto extraTime = detail::parseInt(fields[ExtraTime]);
    if (!extraTime || (*extraTime != 0 && *extraTime != 1)) {
        row.fail("invalid extra_time '" + fields[ExtraTime] + "': expected 0 or 1");
    }
    result.extraTime = *extraTime == 1;

    const bool hasPenA = !fields[PenA].empty();
    const bool hasPenB = !fields[PenB].empty();
    if (hasPenA != hasPenB) {
        row.fail("penalties need both pen_a and pen_b, or neither");
    }
    if (hasPenA) {
        result.penalties = core::PenaltyShootout{row.count(fields[PenA], "penalties pen_a"),
                                                 row.count(fields[PenB], "penalties pen_b")};
    }

    if (result.stage == core::Stage::Group) {
        if (result.extraTime || result.penalties) {
            row.fail("a group match has no extra time or penalties");
        }
        return result;
    }

    // Knockout match: a draw after 90 minutes goes to extra time, then to penalties.
    if (result.isDraw()) {
        if (!result.extraTime || !result.penalties) {
            row.fail("a knockout match cannot end in a draw without extra time and penalties");
        }
        if (result.penalties->goalsA == result.penalties->goalsB) {
            row.fail("penalties cannot end level");
        }
    } else if (result.penalties) {
        row.fail("penalties given for a match that was not drawn");
    }
    return result;
}

}  // namespace

core::FixedResults parseResults(std::istream& in, const std::string& sourceName,
                                const std::map<std::string, core::TeamId>& index) {
    const auto lines = detail::readNonBlankLines(in);
    if (lines.empty()) {
        throw core::InputError(sourceName, 0, "file is empty");
    }
    if (lines.front().text != kResultsHeader) {
        throw core::InputError(sourceName, lines.front().number,
                               "invalid header, expected '" + std::string(kResultsHeader) + "'");
    }

    core::FixedResults fixed;
    for (auto it = lines.begin() + 1; it != lines.end(); ++it) {
        const RowParser row(sourceName, it->number);
        core::MatchResult result = parseResultRow(detail::splitCsvLine(it->text), row, index);
        if (!fixed.byMatchNumber.emplace(result.matchNumber, result).second) {
            row.fail("duplicate match " + std::to_string(result.matchNumber));
        }
    }
    return fixed;
}

core::FixedResults readResults(const std::filesystem::path& path,
                               const std::map<std::string, core::TeamId>& index) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw core::InputError(path.string(), 0, "cannot open file");
    }
    return parseResults(file, path.string(), index);
}

}  // namespace eurosim::io

#include "eurosim/io/teams_reader.hpp"

#include "eurosim/core/input_error.hpp"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <set>
#include <string_view>
#include <utility>

#include "csv.hpp"

namespace eurosim::io {

namespace {

inline constexpr std::string_view kTeamsHeader =
    "code,name,group,position,elo,host,volatility,penalty_skill";
inline constexpr std::size_t kTeamsColumnCount = 8;
inline constexpr double kMinPenaltySkill = -1.0;
inline constexpr double kMaxPenaltySkill = 1.0;

enum Column : std::size_t { Code, Name, Group, Position, Elo, Host, Volatility, PenaltySkill };

class RowParser {
public:
    RowParser(const std::string& sourceName, int line) : sourceName_(sourceName), line_(line) {}

    [[noreturn]] void fail(const std::string& message) const {
        throw core::InputError(sourceName_, line_, message);
    }

    [[nodiscard]] double number(const std::string& field, const char* column) const {
        const auto value = detail::parseDouble(field);
        if (!value) {
            fail(std::string("invalid ") + column + " '" + field + "': expected a number");
        }
        return *value;
    }

private:
    const std::string& sourceName_;
    int line_;
};

core::Team parseTeamRow(const std::vector<std::string>& fields, const RowParser& row) {
    if (fields.size() != kTeamsColumnCount) {
        row.fail("expected " + std::to_string(kTeamsColumnCount) + " columns, got " +
                 std::to_string(fields.size()));
    }
    core::Team team;
    team.code = fields[Code];
    team.name = fields[Name];
    if (team.code.empty()) {
        row.fail("empty team code");
    }

    const std::string& group = fields[Group];
    if (group.size() != 1 || group[0] < 'A' || group[0] >= 'A' + core::kGroupCount) {
        row.fail("invalid group '" + group + "': expected a letter A-F");
    }
    team.group = group[0];

    const auto position = detail::parseInt(fields[Position]);
    if (!position || *position < 1 || *position > core::kTeamsPerGroup) {
        row.fail("invalid position '" + fields[Position] + "': expected 1-4");
    }
    team.groupPosition = *position;

    team.elo = row.number(fields[Elo], "elo");

    const auto host = detail::parseInt(fields[Host]);
    if (!host || (*host != 0 && *host != 1)) {
        row.fail("invalid host '" + fields[Host] + "': expected 0 or 1");
    }
    team.isHost = *host == 1;

    team.volatility = row.number(fields[Volatility], "volatility");
    if (team.volatility < 0.0) {
        row.fail("invalid volatility '" + fields[Volatility] + "': must not be negative");
    }

    team.penaltySkill = row.number(fields[PenaltySkill], "penalty_skill");
    if (team.penaltySkill < kMinPenaltySkill || team.penaltySkill > kMaxPenaltySkill) {
        row.fail("invalid penalty_skill '" + fields[PenaltySkill] + "': expected -1..1");
    }
    return team;
}

int slotOf(const core::Team& team) {
    return core::groupIndex(team.group) * core::kTeamsPerGroup + (team.groupPosition - 1);
}

}  // namespace

std::vector<core::Team> parseTeams(std::istream& in, const std::string& sourceName) {
    const auto lines = detail::readNonBlankLines(in);
    if (lines.empty()) {
        throw core::InputError(sourceName, 0, "file is empty");
    }
    if (lines.front().text != kTeamsHeader) {
        throw core::InputError(sourceName, lines.front().number,
                               "invalid header, expected '" + std::string(kTeamsHeader) + "'");
    }

    std::vector<core::Team> teams;
    std::set<std::string> codes;
    std::set<int> slots;
    for (auto it = lines.begin() + 1; it != lines.end(); ++it) {
        const RowParser row(sourceName, it->number);
        core::Team team = parseTeamRow(detail::splitCsvLine(it->text), row);
        if (!codes.insert(team.code).second) {
            row.fail("duplicate team code '" + team.code + "'");
        }
        if (!slots.insert(slotOf(team)).second) {
            row.fail(std::string("duplicate group position ") + team.group +
                     std::to_string(team.groupPosition));
        }
        teams.push_back(std::move(team));
    }

    if (teams.size() != static_cast<std::size_t>(core::kTeamCount)) {
        throw core::InputError(sourceName, 0,
                               "expected " + std::to_string(core::kTeamCount) + " teams, got " +
                                   std::to_string(teams.size()));
    }

    // 24 teams with unique (group, position) pairs fill every slot exactly once.
    std::ranges::sort(teams, {}, slotOf);
    for (std::size_t i = 0; i < teams.size(); ++i) {
        teams[i].id = static_cast<core::TeamId>(i);
    }
    return teams;
}

std::vector<core::Team> readTeams(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw core::InputError(path.string(), 0, "cannot open file");
    }
    return parseTeams(file, path.string());
}

std::map<std::string, core::TeamId> indexByCode(const std::vector<core::Team>& teams) {
    std::map<std::string, core::TeamId> index;
    for (const auto& team : teams) {
        index.emplace(team.code, team.id);
    }
    return index;
}

}  // namespace eurosim::io

#include "eurosim/report/console_report.hpp"

#include "eurosim/core/types.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eurosim::report {

namespace {

inline constexpr double kPercent = 100.0;

[[nodiscard]] const core::Team& teamById(std::span<const core::Team> teams, core::TeamId id) {
    assert(id < teams.size() && teams[id].id == id);
    return teams[id];
}

[[nodiscard]] double probability(std::int64_t count, const montecarlo::Stats& stats) {
    assert(stats.runs() > 0);
    return static_cast<double>(count) / static_cast<double>(stats.runs());
}

// std::format without the 'L' option always uses the "C" locale: a dot as decimal separator.
[[nodiscard]] std::string percent(double p) {
    return std::format("{:5.1f}", p * kPercent);
}

[[nodiscard]] std::string_view stageLabel(core::Stage stage) {
    switch (stage) {
    case core::Stage::Group:
        return "Group";
    case core::Stage::RoundOf16:
        return "R16";
    case core::Stage::QuarterFinal:
        return "QF";
    case core::Stage::SemiFinal:
        return "SF";
    case core::Stage::Final:
        return "Final";
    }
    return "?";
}

}  // namespace

void printSummary(std::ostream& out, const montecarlo::Stats& stats,
                  std::span<const core::Team> teams) {
    std::vector<core::TeamId> order;
    for (const auto& team : teams) {
        order.push_back(team.id);
    }
    std::ranges::sort(order, [&](core::TeamId a, core::TeamId b) {
        const auto countA = stats.championCount(a);
        const auto countB = stats.championCount(b);
        if (countA != countB) {
            return countA > countB;
        }
        return teamById(teams, a).code < teamById(teams, b).code;
    });

    out << std::format("{:<5}{:<4}{:>6}{:>7}{:>7}{:>7}{:>7}{:>7}  {}\n", "TEAM", "GRP", "ELO",
                       "R16", "QF", "SF", "FINAL", "WIN", "95% CI");
    for (const core::TeamId id : order) {
        const auto& team = teamById(teams, id);
        const auto win = montecarlo::estimate(stats.championCount(id), stats.runs());
        out << std::format(
            "{:<5}{:<4}{:>6.0f}{:>7}{:>7}{:>7}{:>7}{:>7}  [{:.1f}, {:.1f}]\n", team.code,
            team.group, team.elo,
            percent(probability(stats.reachedCount(id, core::Stage::RoundOf16), stats)),
            percent(probability(stats.reachedCount(id, core::Stage::QuarterFinal), stats)),
            percent(probability(stats.reachedCount(id, core::Stage::SemiFinal), stats)),
            percent(probability(stats.reachedCount(id, core::Stage::Final), stats)), percent(win.p),
            win.ciLow * kPercent, win.ciHigh * kPercent);
    }
}

void printGroups(std::ostream& out, const montecarlo::Stats& stats,
                 std::span<const core::Team> teams) {
    for (int g = 0; g < core::kGroupCount; ++g) {
        out << std::format("{:<9}{:>7}{:>7}{:>7}{:>7}{:>10}\n",
                           std::format("Group {}", core::groupLetter(g)), "1st", "2nd", "3rd",
                           "4th", "3rd adv.");
        for (const auto& team : teams) {
            if (team.group != core::groupLetter(g)) {
                continue;
            }
            out << std::format("  {:<7}", team.code);
            for (int place = 1; place <= core::kTeamsPerGroup; ++place) {
                out << std::format(
                    "{:>7}", percent(probability(stats.groupPositionCount(team.id, place), stats)));
            }
            out << std::format("{:>10}\n",
                               percent(probability(stats.advancedAsThirdCount(team.id), stats)));
        }
    }
}

void printTopFinals(std::ostream& out, const montecarlo::Stats& stats,
                    std::span<const core::Team> teams, int count) {
    std::vector<std::pair<montecarlo::Stats::FinalPair, std::int64_t>> finals(
        stats.finals().begin(), stats.finals().end());
    std::ranges::stable_sort(finals, std::ranges::greater{},
                             [](const auto& f) { return f.second; });

    out << "Most likely finals:\n";
    const auto shown = std::min(finals.size(), static_cast<std::size_t>(std::max(count, 0)));
    for (std::size_t i = 0; i < shown; ++i) {
        const auto& [pair, occurrences] = finals[i];
        out << std::format("  {} - {}  {}%\n", teamById(teams, pair.first).code,
                           teamById(teams, pair.second).code,
                           percent(probability(occurrences, stats)));
    }
}

void printRoundOf16Opponents(std::ostream& out, const montecarlo::Stats& stats,
                             std::span<const core::Team> teams, core::TeamId team, int count) {
    std::vector<std::pair<core::TeamId, std::int64_t>> opponents;
    for (const auto& opponent : teams) {
        if (const auto n = stats.roundOf16OpponentCount(team, opponent.id); n > 0) {
            opponents.emplace_back(opponent.id, n);
        }
    }
    std::ranges::stable_sort(opponents, std::ranges::greater{},
                             [](const auto& o) { return o.second; });

    out << std::format("Most likely round of 16 opponents of {}:\n", teamById(teams, team).code);
    const auto shown = std::min(opponents.size(), static_cast<std::size_t>(std::max(count, 0)));
    for (std::size_t i = 0; i < shown; ++i) {
        out << std::format("  {:<5}{}%\n", teamById(teams, opponents[i].first).code,
                           percent(probability(opponents[i].second, stats)));
    }
}

void printSingleTournament(std::ostream& out, const core::TournamentOutcome& outcome,
                           std::span<const core::Team> teams) {
    for (const auto& match : outcome.matches) {
        out << std::format("M{:<3}{:<6}{} {}-{} {}", match.matchNumber, stageLabel(match.stage),
                           teamById(teams, match.teamA).code, match.goalsA, match.goalsB,
                           teamById(teams, match.teamB).code);
        if (match.extraTime) {
            out << " a.e.t.";
        }
        if (match.penalties) {
            out << std::format(", pens {}-{}", match.penalties->goalsA, match.penalties->goalsB);
        }
        out << '\n';
    }

    for (int g = 0; g < core::kGroupCount; ++g) {
        out << std::format("Group {}:", core::groupLetter(g));
        const auto& standing = outcome.groupStandings[static_cast<std::size_t>(g)];
        for (std::size_t place = 0; place < standing.size(); ++place) {
            out << std::format(" {}. {}", place + 1, teamById(teams, standing[place]).code);
        }
        out << '\n';
    }
    out << std::format("Champion: {}\n", teamById(teams, outcome.champion).code);
}

}  // namespace eurosim::report

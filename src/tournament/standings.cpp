#include "eurosim/tournament/standings.hpp"

#include <algorithm>
#include <cstddef>
#include <tuple>
#include <vector>

namespace eurosim::tournament {

namespace {

inline constexpr int kPointsForWin = 3;
inline constexpr int kPointsForDraw = 1;

bool contains(std::span<const core::TeamId> among, core::TeamId team) {
    return std::ranges::find(among, team) != among.end();
}

const core::Team& teamOf(std::span<const core::Team> teams, core::TeamId id) {
    return teams[static_cast<std::size_t>(id)];
}

/// Key of criteria (a)-(c): points, goal difference and goals scored, compared descending.
std::tuple<int, int, int> headToHeadKey(const StandingRow& row) {
    return {row.points(), row.goalDiff(), row.goalsFor};
}

/// Orders teams that are level on points (art. 18.01, 18.02). Appends the result to `out`.
void orderTied(const std::vector<core::TeamId>& tied,
               std::span<const core::MatchResult> groupMatches,
               std::span<const core::TeamId> groupTeams, std::span<const core::Team> teams,
               std::vector<core::TeamId>& out) {
    if (tied.size() == 1) {
        out.push_back(tied.front());
        return;
    }

    // (a)-(c): mini-table of the matches between the tied teams only.
    std::vector<StandingRow> mini;
    mini.reserve(tied.size());
    for (const core::TeamId team : tied) {
        mini.push_back(computeRow(team, groupMatches, tied));
    }
    std::ranges::stable_sort(mini, [](const StandingRow& lhs, const StandingRow& rhs) {
        return headToHeadKey(lhs) > headToHeadKey(rhs);
    });

    for (std::size_t begin = 0; begin < mini.size();) {
        std::size_t end = begin + 1;
        while (end < mini.size() && headToHeadKey(mini[end]) == headToHeadKey(mini[begin])) {
            ++end;
        }
        std::vector<core::TeamId> block;
        for (std::size_t i = begin; i < end; ++i) {
            block.push_back(mini[i].team);
        }

        if (block.size() == 1) {
            out.push_back(block.front());
        } else if (block.size() < tied.size()) {
            // (d): reapply (a)-(c) exclusively to the teams that are still level.
            orderTied(block, groupMatches, groupTeams, teams, out);
        } else {
            // (e) overall goal difference, (f) overall goals scored; (g) and (h) are skipped;
            // (i) replaced by the higher pre-tournament Elo, then the team code.
            std::ranges::sort(block, [&](core::TeamId lhs, core::TeamId rhs) {
                const StandingRow a = computeRow(lhs, groupMatches, groupTeams);
                const StandingRow b = computeRow(rhs, groupMatches, groupTeams);
                const core::Team& teamA = teamOf(teams, lhs);
                const core::Team& teamB = teamOf(teams, rhs);
                if (a.goalDiff() != b.goalDiff()) {
                    return a.goalDiff() > b.goalDiff();
                }
                if (a.goalsFor != b.goalsFor) {
                    return a.goalsFor > b.goalsFor;
                }
                if (teamA.elo != teamB.elo) {
                    return teamA.elo > teamB.elo;
                }
                return teamA.code < teamB.code;
            });
            out.insert(out.end(), block.begin(), block.end());
        }
        begin = end;
    }
}

}  // namespace

int StandingRow::points() const {
    return kPointsForWin * wins + kPointsForDraw * draws;
}

int StandingRow::goalDiff() const {
    return goalsFor - goalsAgainst;
}

StandingRow computeRow(core::TeamId team, std::span<const core::MatchResult> matches,
                       std::span<const core::TeamId> among) {
    StandingRow row{.team = team};
    for (const core::MatchResult& match : matches) {
        if (!contains(among, match.teamA) || !contains(among, match.teamB)) {
            continue;
        }
        int scored = 0;
        int conceded = 0;
        if (match.teamA == team) {
            scored = match.goalsA;
            conceded = match.goalsB;
        } else if (match.teamB == team) {
            scored = match.goalsB;
            conceded = match.goalsA;
        } else {
            continue;
        }
        ++row.played;
        row.goalsFor += scored;
        row.goalsAgainst += conceded;
        if (scored > conceded) {
            ++row.wins;
        } else if (scored == conceded) {
            ++row.draws;
        } else {
            ++row.losses;
        }
    }
    return row;
}

std::array<core::TeamId, 4> rankGroup(const std::array<core::TeamId, 4>& groupTeams,
                                      std::span<const core::MatchResult> groupMatches,
                                      std::span<const core::Team> teams) {
    std::vector<StandingRow> overall;
    overall.reserve(groupTeams.size());
    for (const core::TeamId team : groupTeams) {
        overall.push_back(computeRow(team, groupMatches, groupTeams));
    }
    // Art. 18.01: teams are ranked by points first.
    std::ranges::stable_sort(overall, [](const StandingRow& lhs, const StandingRow& rhs) {
        return lhs.points() > rhs.points();
    });

    std::vector<core::TeamId> order;
    order.reserve(groupTeams.size());
    for (std::size_t begin = 0; begin < overall.size();) {
        std::size_t end = begin + 1;
        while (end < overall.size() && overall[end].points() == overall[begin].points()) {
            ++end;
        }
        std::vector<core::TeamId> tied;
        for (std::size_t i = begin; i < end; ++i) {
            tied.push_back(overall[i].team);
        }
        orderTied(tied, groupMatches, groupTeams, teams, order);
        begin = end;
    }

    std::array<core::TeamId, 4> result{};
    std::ranges::copy(order, result.begin());
    return result;
}

}  // namespace eurosim::tournament

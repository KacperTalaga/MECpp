#include "eurosim/core/interfaces.hpp"
#include "eurosim/testing/null_rating_updater.hpp"
#include "eurosim/testing/scripted_match_simulator.hpp"
#include "eurosim/testing/test_teams.hpp"
#include "eurosim/tournament/euro24_tournament.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>

#include "tournament_test_helpers.hpp"

namespace core = eurosim::core;
namespace testing = eurosim::testing;
using eurosim::tournament::Euro24Tournament;
using namespace eurosim::tournament_test;

namespace {

/// Counts update() calls. Test only: a mutable counter is not thread-safe.
class CountingUpdater final : public core::IRatingUpdater {
public:
    [[nodiscard]] core::TeamState initialState(const core::Team& team,
                                               core::Rng& /*rng*/) const override {
        return {.currentElo = team.elo, .formOffset = 0.0};
    }
    void update(const core::MatchResult& /*result*/, const core::Team& /*a*/,
                const core::Team& /*b*/, core::TeamState& /*stateA*/,
                core::TeamState& /*stateB*/) const override {
        ++calls;
    }
    mutable int calls = 0;
};

/// Picks a random 1–0 winner; consumes randomness in every match.
class CoinFlipSimulator final : public core::IMatchSimulator {
public:
    [[nodiscard]] core::MatchResult play(const core::MatchContext& context, int matchNumber,
                                         core::Rng& rng) const override {
        core::MatchResult result{.matchNumber = matchNumber,
                                 .stage = context.stage,
                                 .teamA = context.a.id,
                                 .teamB = context.b.id};
        if (rng.bernoulli(0.5)) {
            result.goalsA = 1;
        } else {
            result.goalsB = 1;
        }
        return result;
    }
};

core::MatchResult fixedResult(int matchNumber, core::TeamId teamA, core::TeamId teamB, int goalsA,
                              int goalsB) {
    return core::MatchResult{.matchNumber = matchNumber,
                             .stage = core::stageOfMatch(matchNumber),
                             .teamA = teamA,
                             .teamB = teamB,
                             .goalsA = goalsA,
                             .goalsB = goalsB};
}

const core::MatchResult& matchNo(const core::TournamentOutcome& outcome, int matchNumber) {
    return outcome.matches[static_cast<std::size_t>(matchNumber - 1)];
}

}  // namespace

TEST_CASE("Strongest team wins when the simulator favours higher Elo", "[tournament]") {
    // makeTestTeams(): elo = 2000 - 10 * id, so GER (id 0) is strongest;
    // scripted default: the stronger team wins 1–0.
    const auto teams = testing::makeTestTeams();
    const testing::ScriptedMatchSimulator simulator;
    const testing::NullRatingUpdater updater;
    const Euro24Tournament tournament(teams, simulator, updater);
    core::Rng rng(1);

    const auto outcome = tournament.run({}, rng);
    REQUIRE(outcome.champion == GER);
    REQUIRE(outcome.matches.size() == 51);
    REQUIRE(std::ranges::is_sorted(outcome.matches, {}, &core::MatchResult::matchNumber));
    REQUIRE(outcome.matches.front().matchNumber == 1);
    REQUIRE(outcome.matches.back().matchNumber == 51);
    for (const auto& m : outcome.matches) {
        REQUIRE(m.stage == core::stageOfMatch(m.matchNumber));
    }

    // Every group ends in draw order; all thirds have 3 pts, GD -1, so Elo picks A, B, C, D.
    for (int g = 0; g < 6; ++g) {
        REQUIRE(outcome.groupStandings[static_cast<std::size_t>(g)] == groupTeams(g));
    }
    REQUIRE(outcome.qualifiedThirds == std::array<core::TeamId, 4>{HUN, ITA, SRB, AUT});
    // ABCD: 1B–3A, 1C–3D, 1E–3B, 1F–3C.
    REQUIRE(matchNo(outcome, 39).teamB == HUN);
    REQUIRE(matchNo(outcome, 40).teamB == AUT);
    REQUIRE(matchNo(outcome, 43).teamB == ITA);
    REQUIRE(matchNo(outcome, 41).teamB == SRB);
}

TEST_CASE("Exactly 16, 8, 4, 2 teams reach each knockout stage", "[tournament]") {
    const auto teams = testing::makeTestTeams();
    const CoinFlipSimulator simulator;
    const testing::NullRatingUpdater updater;
    const Euro24Tournament tournament(teams, simulator, updater);

    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        core::Rng rng(seed);
        const auto outcome = tournament.run({}, rng);
        std::map<core::Stage, int> atLeast;
        for (const core::Stage stage : outcome.reached) {
            for (int s = 0; s <= static_cast<int>(stage); ++s) {
                ++atLeast[static_cast<core::Stage>(s)];
            }
        }
        REQUIRE(atLeast[core::Stage::Group] == 24);
        REQUIRE(atLeast[core::Stage::RoundOf16] == 16);
        REQUIRE(atLeast[core::Stage::QuarterFinal] == 8);
        REQUIRE(atLeast[core::Stage::SemiFinal] == 4);
        REQUIRE(atLeast[core::Stage::Final] == 2);
        REQUIRE(outcome.reached[outcome.champion] == core::Stage::Final);
        REQUIRE(matchNo(outcome, 51).winner() == outcome.champion);
    }
}

TEST_CASE("Fixed group result overrides the simulator", "[tournament]") {
    const auto teams = testing::makeTestTeams();
    const testing::ScriptedMatchSimulator simulator;
    const testing::NullRatingUpdater updater;
    const Euro24Tournament tournament(teams, simulator, updater);
    core::Rng rng(1);

    core::FixedResults fixed;
    fixed.byMatchNumber[1] = fixedResult(1, SCO, GER, 3, 0);  // given in reverse orientation
    const auto outcome = tournament.run(fixed, rng);
    const auto& m1 = matchNo(outcome, 1);
    REQUIRE(m1.teamA == GER);
    REQUIRE(m1.teamB == SCO);
    REQUIRE(m1.goalsA == 0);
    REQUIRE(m1.goalsB == 3);
}

TEST_CASE("Fixed knockout result in reverse orientation swaps penalties", "[tournament]") {
    const auto teams = testing::makeTestTeams();
    const testing::ScriptedMatchSimulator simulator;
    const testing::NullRatingUpdater updater;
    const Euro24Tournament tournament(teams, simulator, updater);
    core::Rng rng(1);

    // Scripted groups end in draw order, so match 37 (1A–2C) is GER–DEN.
    core::FixedResults fixed;
    auto r = fixedResult(37, DEN, GER, 1, 1);
    r.extraTime = true;
    r.penalties = core::PenaltyShootout{.goalsA = 4, .goalsB = 2};  // DEN wins
    fixed.byMatchNumber[37] = r;

    const auto outcome = tournament.run(fixed, rng);
    const auto& m37 = matchNo(outcome, 37);
    REQUIRE(m37.teamA == GER);
    REQUIRE(m37.penalties->goalsA == 2);
    REQUIRE(m37.penalties->goalsB == 4);
    REQUIRE(m37.winner() == DEN);
    REQUIRE(outcome.reached[DEN] >= core::Stage::QuarterFinal);
    REQUIRE(outcome.reached[GER] == core::Stage::RoundOf16);
}

TEST_CASE("Rating updater is called after every match including fixed ones", "[tournament]") {
    const auto teams = testing::makeTestTeams();
    const testing::ScriptedMatchSimulator simulator;
    const CountingUpdater updater;
    const Euro24Tournament tournament(teams, simulator, updater);
    core::Rng rng(1);

    core::FixedResults fixed;
    fixed.byMatchNumber[1] = fixedResult(1, GER, SCO, 5, 1);
    (void)tournament.run(fixed, rng);
    REQUIRE(updater.calls == 51);
}

TEST_CASE("Same seed gives the same outcome", "[tournament]") {
    const auto teams = testing::makeTestTeams();
    const CoinFlipSimulator simulator;
    const testing::NullRatingUpdater updater;
    const Euro24Tournament tournament(teams, simulator, updater);

    core::Rng first(5);
    core::Rng second(5);
    const auto a = tournament.run({}, first);
    const auto b = tournament.run({}, second);
    REQUIRE(a.champion == b.champion);
    REQUIRE(a.groupStandings == b.groupStandings);
    REQUIRE(a.reached == b.reached);
    for (std::size_t i = 0; i < a.matches.size(); ++i) {
        REQUIRE(a.matches[i].teamA == b.matches[i].teamA);
        REQUIRE(a.matches[i].teamB == b.matches[i].teamB);
        REQUIRE(a.matches[i].goalsA == b.matches[i].goalsA);
        REQUIRE(a.matches[i].goalsB == b.matches[i].goalsB);
    }
}

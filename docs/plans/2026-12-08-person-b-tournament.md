# Osoba B — regulamin i turniej (`tournament/`) — plan implementacji

> **Dla agentów:** jeśli masz skill `superpowers:subagent-driven-development` (zalecany) lub `superpowers:executing-plans`, użyj go do realizacji planu zadanie po zadaniu. W przeciwnym razie wykonuj zadania po kolei. Kroki mają checkboxy (`- [ ]`). Przed startem przeczytaj [AGENTS.md](../../AGENTS.md). **Warunek startu: M0 zmergowany do `main`.**

**Cel:** pełny format UEFA EURO 2024 — terminarz, tabele z tie-breakerami art. 18, ranking i przydział trzecich miejsc, drabinka do finału — jako `Euro24Tournament` implementujący `core::ITournament`, z walidacją scenariuszy.

**Architektura:** `eurosim_tournament` zależy tylko od `eurosim_core`. Wszystkie stałe formatu żyją w `euro24_format.{hpp,cpp}`. Logika jest w czystych funkcjach (tabela, trzecie miejsca, drabinka) testowanych osobno; `Euro24Tournament` je składa. Mecze symuluje wstrzyknięty `IMatchSimulator` — w testach `ScriptedMatchSimulator` z `tests/support/`.

**Stack:** C++20, Catch2 v3.

**Spec:** [docs/2026-12-08-euro-sim-design.md](../2026-12-08-euro-sim-design.md) — sekcje 6.4, 6.5, 8. Diagramy: [tournament-format.md](../analysis/tournament-format.md), [flows.md §3, §6, §7](../analysis/flows.md), [architecture.md §5](../analysis/architecture.md).

## Global Constraints

- Wszystko z [M0 — Global Constraints](2026-12-08-m0-foundation.md#global-constraints).
- Niezmiennik `TeamId`: `teams[g * 4 + p - 1]` to drużyna z grupy `g` (0–5) i pozycji losowania `p` (1–4).
- Tie-breakery (spec 6.4): (a) pkt h2h, (b) różnica bramek h2h, (c) bramki h2h, (d) ponownie (a)–(c) tylko dla nadal równych, (e) różnica bramek ogółem, (f) bramki ogółem, (g) karne — pomijamy, (h) fair play — pomijamy, (i) wyższe ELO przed turniejem (`Team::elo`), potem kod drużyny alfabetycznie. **Bez losowania.**
- Ranking 3. miejsc: punkty, różnica bramek, bramki zdobyte, zwycięstwa, ELO, kod.
- Drabinka (spec 6.5): 37: 1A–2C, 38: 2A–2B, 39: 1B–3A/D/E/F, 40: 1C–3D/E/F, 41: 1F–3A/B/C, 42: 2D–2E, 43: 1E–3A/B/C/D, 44: 1D–2F; QF 45: W39–W37, 46: W41–W42, 47: W43–W44, 48: W40–W38 (zweryfikowane z oficjalnym terminarzem w B1); SF 49: W45–W46, 50: W47–W48; F 51: W49–W50.
- Tabele regulaminowe (terminarz 1–36, 15 kombinacji 3. miejsc) **przepisuje człowiek z dokumentów UEFA** ze źródłem w komentarzu — agent ich nie zgaduje.
- Obiekt `Euro24Tournament` jest współdzielony przez wątki: metody `const`, zero stanu mutowalnego.

## Review Focus

1. **Wynik w pliku scenariusza w odwrotnej orientacji** (`SCO,GER,1,5` zamiast `GER,SCO,5,1`) — akceptowany i znormalizowany do orientacji z terminarza (goli zamienione). Test w B6.
2. **Grupa, w której wszystkie 4 drużyny mają tyle samo punktów** (Euro 2024, grupa E) — poprawna kolejność przez kryteria h2h dla całej czwórki. Test w B2.
3. **Ustalony mecz pucharowy, którego obsada zależy od nieustalonych meczów** — `InputError` przed symulacją, nie zły wynik w trakcie. Test w B6.
4. **Ustalony ćwierćfinał z parą drużyn niezgodną z wyliczoną drabinką** — `InputError` z numerem meczu. Test w B6.
5. **Dynamiczne ELO po meczu ustalonym** — `IRatingUpdater::update` jest wołane także dla meczów wziętych z pliku. Test w B5.

---

## Struktura plików

```
src/tournament/CMakeLists.txt
src/tournament/include/eurosim/tournament/euro24_format.hpp   # stałe formatu
src/tournament/include/eurosim/tournament/standings.hpp       # StandingRow, computeRow, rankGroup
src/tournament/include/eurosim/tournament/third_place.hpp     # rankThirds, thirdPlaceKey, allocationFor
src/tournament/include/eurosim/tournament/bracket.hpp         # Fixture, roundOf16Fixtures, feederFixture
src/tournament/include/eurosim/tournament/euro24_tournament.hpp
src/tournament/euro24_format.cpp, standings.cpp, third_place.cpp, bracket.cpp, euro24_tournament.cpp
tests/tournament/CMakeLists.txt
tests/tournament/format_test.cpp, standings_test.cpp, third_place_test.cpp, bracket_test.cpp,
tests/tournament/euro24_tournament_test.cpp, validate_test.cpp, real_euro2024_test.cpp
data/results_euro2024.csv
```

---

### Task B1: Stałe formatu Euro 2024

**Files:**
- Create: `src/tournament/CMakeLists.txt`, `src/tournament/include/eurosim/tournament/euro24_format.hpp`, `src/tournament/euro24_format.cpp`
- Test: `tests/tournament/CMakeLists.txt`, `tests/tournament/format_test.cpp`

**Interfaces:**
- Produces:

```cpp
namespace eurosim::tournament {
struct GroupFixture { int matchNumber; int group; int matchday; int positionA; int positionB; };
/// Transcribed from the official UEFA EURO 2024 match schedule (source in .cpp comment). Sorted by matchNumber.
extern const std::array<GroupFixture, core::kGroupMatchCount> kGroupFixtures;

enum class SlotKind { Winner, RunnerUp, ThirdPlace };
struct Slot { SlotKind kind; int group; };            // group ignored for ThirdPlace
struct RoundOf16Match { int matchNumber; Slot a; Slot b; };
extern const std::array<RoundOf16Match, 8> kRoundOf16;        // matches 37–44 (Global Constraints)
struct FeederMatch { int matchNumber; int winnerOfA; int winnerOfB; };
extern const std::array<FeederMatch, 4> kQuarterFinals;       // 45–48
extern const std::array<FeederMatch, 2> kSemiFinals;          // 49–50
extern const FeederMatch kFinal;                              // 51

/// Third-placed opponents of group winners 1B, 1C, 1E, 1F for one combination of qualifying groups.
struct ThirdPlaceAllocation { std::string_view groups; std::array<char, 4> opponentsOf1B1C1E1F; };
/// All 15 combinations, transcribed from the UEFA EURO 2024 regulations annex (source in .cpp comment).
extern const std::array<ThirdPlaceAllocation, 15> kThirdPlaceAllocations;
}
```

Wzór pozycji w kolejkach (spec 6.4): kolejka 1: 1–2, 3–4; kolejka 2: 1–3, 2–4; kolejka 3: 4–1, 2–3.

- [ ] **Step 1: Testy strukturalne (wychwytują błędy przy przepisywaniu)**

```cpp
TEST_CASE("Group schedule covers every pair once in UEFA matchday pattern", "[tournament][format]") {
    for (int g = 0; g < 6; ++g) {
        std::set<std::pair<int, int>> pairs;
        for (const auto& f : tournament::kGroupFixtures)
            if (f.group == g) pairs.insert(std::minmax(f.positionA, f.positionB));
        REQUIRE(pairs.size() == 6);
    }
    for (const auto& f : tournament::kGroupFixtures) {
        auto p = std::minmax(f.positionA, f.positionB);
        if (f.matchday == 1) REQUIRE((p == std::pair{1, 2} || p == std::pair{3, 4}));
        if (f.matchday == 2) REQUIRE((p == std::pair{1, 3} || p == std::pair{2, 4}));
        if (f.matchday == 3) REQUIRE((p == std::pair{1, 4} || p == std::pair{2, 3}));
    }
}
TEST_CASE("Match numbers are 1–36 ascending and matchdays follow timeline cutoffs", "[tournament][format]") {
    for (int i = 0; i < 36; ++i) {
        const auto& f = tournament::kGroupFixtures[i];
        REQUIRE(f.matchNumber == i + 1);
        REQUIRE(f.matchday == (f.matchNumber - 1) / 12 + 1);   // core::kTimelineCutoffs: MD1 = 1–12, MD2 = 13–24, MD3 = 25–36
    }
    REQUIRE(tournament::kGroupFixtures[0].group == 0);        // match 1: GER–SCO
    REQUIRE(tournament::kGroupFixtures[0].positionA == 1);
    REQUIRE(tournament::kGroupFixtures[0].positionB == 2);
}
TEST_CASE("All 15 third-place combinations respect allowed groups", "[tournament][format]") {
    const std::array<std::string_view, 4> allowed{"ADEF", "DEF", "ABCD", "ABC"};   // for 1B, 1C, 1E, 1F
    std::set<std::string_view> keys;
    for (const auto& a : tournament::kThirdPlaceAllocations) {
        keys.insert(a.groups);
        REQUIRE(a.groups.size() == 4);
        REQUIRE(std::is_sorted(a.groups.begin(), a.groups.end()));
        std::string used;
        for (int i = 0; i < 4; ++i) {
            REQUIRE(allowed[i].find(a.opponentsOf1B1C1E1F[i]) != std::string_view::npos);
            REQUIRE(a.groups.find(a.opponentsOf1B1C1E1F[i]) != std::string_view::npos);
            used += a.opponentsOf1B1C1E1F[i];
        }
        std::sort(used.begin(), used.end());
        REQUIRE(used == a.groups);          // each qualified third used exactly once
    }
    REQUIRE(keys.size() == 15);
}
TEST_CASE("2024 third-place combination CDEF matches reality", "[tournament][format]") {
    // Real EURO 2024: 1B–3F (ESP–GEO), 1C–3E (ENG–SVK), 1E–3D (ROU–NED), 1F–3C (POR–SVN)
    auto it = std::ranges::find(tournament::kThirdPlaceAllocations, std::string_view{"CDEF"},
                                &tournament::ThirdPlaceAllocation::groups);
    REQUIRE(it != tournament::kThirdPlaceAllocations.end());
    REQUIRE(it->opponentsOf1B1C1E1F == std::array<char, 4>{'F', 'E', 'D', 'C'});
}
TEST_CASE("Knockout tree matches the spec", "[tournament][format]") {
    REQUIRE(tournament::kQuarterFinals[0].matchNumber == 45);
    REQUIRE(tournament::kQuarterFinals[0].winnerOfA == 39); REQUIRE(tournament::kQuarterFinals[0].winnerOfB == 37);
    REQUIRE(tournament::kQuarterFinals[2].winnerOfA == 43); REQUIRE(tournament::kQuarterFinals[2].winnerOfB == 44);   // official: 47 = W43–W44
    REQUIRE(tournament::kFinal.winnerOfA == 49); REQUIRE(tournament::kFinal.winnerOfB == 50);
}
```

- [ ] **Step 2: Run: `cmake --build --preset debug` — Expected: FAIL (brak `euro24_format.hpp`)**
- [ ] **Step 3 (człowiek + agent):** przepisz `kGroupFixtures` z oficjalnego terminarza UEFA EURO 2024 i `kThirdPlaceAllocations` z załącznika regulaminu (link w komentarzu). `kRoundOf16`, `kQuarterFinals`, `kSemiFinals`, `kFinal` — z Global Constraints.
- [ ] **Step 4: Run: `ctest --preset debug -R "\[format\]|Group schedule|Match numbers|third-place|Knockout tree"` — Expected: PASS. Jeśli test „matchdays follow timeline cutoffs” nie przechodzi, numeracja UEFA nie jest chronologiczna — zgłoś to zespołowi (trzeba zmienić `core::kTimelineCutoffs`).**
- [ ] **Step 5: Commit** — `git commit -m "feat(tournament): add EURO 2024 format tables"`

---

### Task B2: Tabela grupy i tie-breakery

**Files:**
- Create: `src/tournament/include/eurosim/tournament/standings.hpp`, `src/tournament/standings.cpp`
- Test: `tests/tournament/standings_test.cpp`

**Interfaces:**
- Produces:

```cpp
namespace eurosim::tournament {
struct StandingRow {
    core::TeamId team; int played = 0, wins = 0, draws = 0, losses = 0, goalsFor = 0, goalsAgainst = 0;
    [[nodiscard]] int points() const;     // 3 * wins + draws
    [[nodiscard]] int goalDiff() const;
};
/// Row of `team` counting only matches whose BOTH teams are in `among` (pass all 4 for the overall row).
[[nodiscard]] StandingRow computeRow(core::TeamId team, std::span<const core::MatchResult> matches,
                                     std::span<const core::TeamId> among);
/// Final order of a group (art. 18 with the simplifications from Global Constraints). Deterministic.
[[nodiscard]] std::array<core::TeamId, 4> rankGroup(const std::array<core::TeamId, 4>& groupTeams,
                                                    std::span<const core::MatchResult> groupMatches,
                                                    std::span<const core::Team> teams);
}
```

Algorytm (tego testy nie wyznaczają jednoznacznie, więc go zapisujemy):

```
rankGroup: sort by overall points desc; for each block of equal points -> orderTied(block)
orderTied(S):
    mini = computeRow(t, matches, S) for t in S
    partition S by (mini.points, mini.goalDiff, mini.goalsFor) desc into sub-blocks
    for each sub-block B:
        if |B| == 1: done
        elif |B| < |S|: orderTied(B)                # (d) reapply only to still-tied teams
        else: sort B by overall goalDiff, overall goalsFor, team elo desc, code asc   # (e), (f), (i)
```

- [ ] **Step 1: Testy** (helper `group(scores)` buduje 6 `MatchResult` grupy A z `makeTestTeams()`: drużyny 0–3, kolejność par jak w `kGroupFixtures` dla grupy A)

```cpp
TEST_CASE("Points decide when nobody is tied", "[tournament][tiebreak]") { /* A wins all, B 2 wins, C 1, D 0 -> {0,1,2,3} */ }

TEST_CASE("Head-to-head breaks a two-way tie before goal difference", "[tournament][tiebreak]") {
    /* B and C on 6 pts, C beat B 1–0, B has better overall GD -> C above B */
}

TEST_CASE("Reapplied head-to-head separates the remaining pair", "[tournament][tiebreak]") {
    // A–B 1–0, C–D 1–0, A–C 1–0, B–D 1–2, D–A 0–2, B–C 1–0.
    // A 9 pts. B, C, D 3 pts. Mini-league B/C/D: all 3 pts, GD 0; goals: B 2, C 1, D 2 -> C last.
    // Reapply to {B, D}: D beat B 2–1 -> D above B, although B has the better overall GD (-1 vs -2).
    REQUIRE(rankGroup(groupA(), matches, teams) == std::array<core::TeamId, 4>{0, 3, 1, 2});
}

TEST_CASE("EURO 2024 group E: four-way tie on points", "[tournament][tiebreak]") {
    // Real results: ROU–UKR 3–0, BEL–SVK 0–1, SVK–UKR 1–2, BEL–ROU 2–0, SVK–ROU 1–1, UKR–BEL 0–0.
    // Everyone 4 pts; h2h = whole group: GD ROU +1, BEL +1, SVK 0, UKR -2; goals ROU 4 > BEL 2.
    // Expected (real): ROU, BEL, SVK, UKR — a pairwise h2h comparison would wrongly put BEL above ROU.
    REQUIRE(rankGroup(groupE(), matches, teams) == std::array<core::TeamId, 4>{ROU, BEL, SVK, UKR});
}

TEST_CASE("EURO 2024 group C: DEN above SVN via Elo instead of fair play", "[tournament][tiebreak]") {
    // Real results: SVN–DEN 1–1, SRB–ENG 0–1, SVN–SRB 1–1, DEN–ENG 1–1, ENG–SVN 0–0, DEN–SRB 0–0.
    // DEN and SVN equal through (f). Reality: fair play decided. Here: rule (i), higher pre-tournament Elo.
    // This test passes only because DEN's Elo > SVN's — it does NOT prove fair play logic.
    // makeTestTeams() gives SVN (id 8) a HIGHER Elo than DEN (id 9), so set it explicitly as in reality:
    auto teams = testing::makeTestTeams(); teams[DEN].elo = 1850; teams[SVN].elo = 1700;
    REQUIRE(rankGroup(groupC(), matches, teams) == std::array<core::TeamId, 4>{ENG, DEN, SVN, SRB});
}

TEST_CASE("Complete tie falls back to Elo then team code", "[tournament][tiebreak]") {
    /* all six matches 0–0: order by Elo desc; with two equal Elo values the lower code comes first */
}
```

- [ ] **Step 2: Run — Expected: FAIL**
- [ ] **Step 3: Zaimplementuj `StandingRow`, `computeRow`, `rankGroup` (algorytm wyżej; komentarze z numerami art. 18)**
- [ ] **Step 4: Run: `ctest --preset debug -R "tiebreak|Points decide|Head-to-head|Reapplied|group E|group C|Complete tie"` — Expected: PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(tournament): rank groups with UEFA head-to-head tiebreakers"`

---

### Task B3: Ranking i przydział trzecich miejsc

**Files:**
- Create: `src/tournament/include/eurosim/tournament/third_place.hpp`, `src/tournament/third_place.cpp`
- Test: `tests/tournament/third_place_test.cpp`

**Interfaces:**
- Consumes: B1, B2.
- Produces:

```cpp
namespace eurosim::tournament {
/// thirdRows[g] = overall row of the team placed 3rd in group g. Returns the best 4, best first.
[[nodiscard]] std::array<core::TeamId, 4> rankThirds(const std::array<StandingRow, 6>& thirdRows,
                                                     std::span<const core::Team> teams);
/// Sorted group letters of the qualified thirds, e.g. "CDEF".
[[nodiscard]] std::string thirdPlaceKey(const std::array<core::TeamId, 4>& qualified, std::span<const core::Team> teams);
[[nodiscard]] const ThirdPlaceAllocation& allocationFor(std::string_view key);   // assert: key exists
}
```

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Thirds are ranked by points, goal difference, goals, wins, Elo", "[tournament][thirds]") {
    /* six rows built by hand; each criterion decides one adjacent pair; check exact top-4 order */
}
TEST_CASE("EURO 2024 thirds produce key CDEF", "[tournament][thirds]") {
    // Real 3rd places: A HUN 3 pts GD -3, B CRO 2, C SVN 3 GD 0, D NED 4, E SVK 4, F GEO 4.
    // Qualified: NED, SVK, GEO, SVN -> key "CDEF"; CRO and HUN out.
    REQUIRE(thirdPlaceKey(rankThirds(rows2024(), teams), teams) == "CDEF");
}
```

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "thirds|Thirds"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(tournament): rank and allocate third-placed teams"`

---

### Task B4: Drabinka

**Files:**
- Create: `src/tournament/include/eurosim/tournament/bracket.hpp`, `src/tournament/bracket.cpp`
- Test: `tests/tournament/bracket_test.cpp`

**Interfaces:**
- Consumes: B1, B3.
- Produces:

```cpp
namespace eurosim::tournament {
struct Fixture { int matchNumber; core::Stage stage; core::TeamId teamA; core::TeamId teamB; };
/// standings[g][place-1]; qualifiedThirds as returned by rankThirds.
[[nodiscard]] std::array<Fixture, 8> roundOf16Fixtures(
    const std::array<std::array<core::TeamId, 4>, 6>& standings,
    const std::array<core::TeamId, 4>& qualifiedThirds, std::span<const core::Team> teams);
/// teamA = winner of feeder.winnerOfA, teamB = winner of feeder.winnerOfB; stage from core::stageOfMatch.
[[nodiscard]] Fixture feederFixture(const FeederMatch& feeder, const std::map<int, core::TeamId>& winnersByMatch);
}
```

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Round of 16 reproduces EURO 2024 pairings", "[tournament][bracket]") {
    // Real final standings (1st, 2nd, 3rd) + thirds from CDEF.
    auto r16 = roundOf16Fixtures(standings2024(), thirds2024(), teams);
    REQUIRE(pair(r16[0]) == pair(GER, DEN));   // 37: 1A–2C
    REQUIRE(pair(r16[1]) == pair(SUI, ITA));   // 38: 2A–2B
    REQUIRE(pair(r16[2]) == pair(ESP, GEO));   // 39: 1B–3F
    REQUIRE(pair(r16[3]) == pair(ENG, SVK));   // 40: 1C–3E
    REQUIRE(pair(r16[4]) == pair(POR, SVN));   // 41: 1F–3C
    REQUIRE(pair(r16[5]) == pair(FRA, BEL));   // 42: 2D–2E
    REQUIRE(pair(r16[6]) == pair(ROU, NED));   // 43: 1E–3D
    REQUIRE(pair(r16[7]) == pair(AUT, TUR));   // 44: 1D–2F
}
TEST_CASE("Feeder fixture takes winners of both feeder matches", "[tournament][bracket]") {
    auto f = feederFixture(kQuarterFinals[0], {{39, ESP}, {37, GER}});
    REQUIRE(f.matchNumber == 45); REQUIRE(f.stage == core::Stage::QuarterFinal);
    REQUIRE(f.teamA == ESP); REQUIRE(f.teamB == GER);
}
```

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "bracket|Round of 16|Feeder"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(tournament): build knockout bracket"`

---

### Task B5: `Euro24Tournament::run`

**Files:**
- Create: `src/tournament/include/eurosim/tournament/euro24_tournament.hpp`, `src/tournament/euro24_tournament.cpp`
- Test: `tests/tournament/euro24_tournament_test.cpp`

**Interfaces:**
- Consumes: B1–B4, `core::ITournament`, `core::IMatchSimulator`, `core::IRatingUpdater`.
- Produces:

```cpp
namespace eurosim::tournament {
class Euro24Tournament final : public core::ITournament {
public:
    /// References must outlive the tournament. teams must satisfy the TeamId invariant.
    Euro24Tournament(const std::vector<core::Team>& teams, const core::IMatchSimulator& simulator,
                     const core::IRatingUpdater& ratingUpdater);
    void validate(const core::FixedResults& fixed) const override;            // Task B6
    [[nodiscard]] core::TournamentOutcome run(const core::FixedResults& fixed, core::Rng& rng) const override;
};
}
```

Kolejność (ważna dla determinizmu): `initialState` dla drużyn 0..23 po kolei; mecze 1..51 rosnąco; dla każdego meczu: wynik ustalony (znormalizowany do orientacji fixture'a: przy odwrotnej kolejności drużyn zamień gole i karne) albo `simulator.play(...)` z `knockout = matchNumber > 36`; potem `ratingUpdater.update(...)`. `reached`: start `Group`; uczestnicy meczów 37–44 → `RoundOf16`, 45–48 → `QuarterFinal`, 49–50 → `SemiFinal`, 51 → `Final`. `champion = winner()` meczu 51. `matches` = 51 wyników rosnąco.

- [ ] **Step 1: Testy** (`ScriptedMatchSimulator` + `NullRatingUpdater` z `tests/support/`)

```cpp
TEST_CASE("Strongest team wins when the simulator favours higher Elo", "[tournament]") {
    // makeTestTeams(): elo = 2000 - 10*id, so GER (id 0) is strongest; scripted default: stronger wins 1–0.
    auto o = tournament().run({}, rng);
    REQUIRE(o.champion == 0);
    REQUIRE(o.matches.size() == 51);
    REQUIRE(std::ranges::is_sorted(o.matches, {}, &core::MatchResult::matchNumber));
}
TEST_CASE("Exactly 16, 8, 4, 2 teams reach each knockout stage", "[tournament]") { /* count reached[] */ }
TEST_CASE("Fixed group result overrides the simulator", "[tournament]") {
    /* fixed match 1: SCO–GER 3–0 given as teamA=SCO -> outcome.matches[0] is GER–SCO 0–3 */
}
TEST_CASE("Rating updater is called after every match including fixed ones", "[tournament]") {
    /* test-local CountingUpdater (mutable counter, test only): 51 calls with one fixed match */
}
TEST_CASE("Same seed gives the same outcome", "[tournament]") {
    /* with a test-local simulator that uses rng (e.g. random 1–0 winner): two runs with Rng(5) are identical */
}
```

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "\[tournament\]"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(tournament): play full EURO 2024 tournament"`

---

### Task B6: `Euro24Tournament::validate` (scenariusze)

**Files:**
- Modify: `src/tournament/euro24_tournament.cpp`
- Test: `tests/tournament/validate_test.cpp`

Reguły (spec 6.5, [flows.md §7](../analysis/flows.md)): mecz grupowy — para musi zgadzać się z `kGroupFixtures` (dowolna orientacja); mecz 37, 38, 42, 44 — wymaga ustalonych wszystkich meczów dwóch grup ze swoich slotów; 39, 40, 41, 43 — wszystkich 36 meczów grupowych; 45–51 — swoich meczów-dostawców (rekurencyjnie). Gdy zależności są ustalone, wylicz obsadę (`rankGroup` → `rankThirds` → `roundOf16Fixtures` / `feederFixture`) i porównaj z parą z pliku (dowolna orientacja). Błąd → `core::InputError("results", 0, "match <n>: <opis>")`.

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Empty and group-only scenarios are valid", "[tournament][validate]") { /* no throw */ }
TEST_CASE("Group result with wrong pairing is rejected", "[tournament][validate]") {
    /* match 1 as GER–HUN -> throws, message contains "match 1" */
}
TEST_CASE("Reversed orientation of a group result is accepted", "[tournament][validate]") { /* SCO–GER for match 1 */ }
TEST_CASE("Knockout result without its dependencies is rejected", "[tournament][validate]") {
    /* only match 45 fixed -> throws "match 45"; match 37 fixed with only group A fixed -> throws */
}
TEST_CASE("Knockout result with wrong pairing is rejected", "[tournament][validate]") {
    /* all group matches + 37–44 fixed consistently, match 45 with a pair that did not qualify -> throws */
}
TEST_CASE("Match 37 needs only groups A and C", "[tournament][validate]") {
    /* groups A and C fully fixed + correct match 37 -> no throw */
}
```

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "validate"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(tournament): validate fixed-result scenarios"`

---

### Task B7 (M2, po A1/A2/A6/A7): Test integracyjny na prawdziwym Euro 2024

**Files:**
- Create: `data/results_euro2024.csv`
- Test: `tests/tournament/real_euro2024_test.cpp` (linkuje `eurosim_io`, `eurosim_model`)

- [ ] **Step 1 (człowiek):** przepisz wszystkie 51 wyników UEFA EURO 2024 do `data/results_euro2024.csv` (format z planu A, Task A2; źródło w `data/README.md`). Dogrywki i karne zgodnie z rzeczywistością.
- [ ] **Step 2: Test**

```cpp
TEST_CASE("Real EURO 2024 results reproduce the real tournament", "[tournament][integration]") {
    auto teams = io::readTeams(EUROSIM_DATA_DIR "/teams_euro2024.csv");
    auto fixed = io::readResults(EUROSIM_DATA_DIR "/results_euro2024.csv", io::indexByCode(teams));
    model::PoissonMatchModel sim{model::ModelParams{}};
    model::EloRatingUpdater elo{model::ModelParams{}};
    tournament::Euro24Tournament t(teams, sim, elo);
    REQUIRE_NOTHROW(t.validate(fixed));
    core::Rng rng(1);
    auto o = t.run(fixed, rng);
    REQUIRE(code(o.groupStandings[4][0]) == "ROU");   // group E winner
    REQUIRE(code(o.groupStandings[2][1]) == "DEN");   // group C runner-up (Elo instead of fair play)
    REQUIRE(thirdKey(o) == "CDEF");
    REQUIRE(code(o.champion) == "ESP");
    REQUIRE(pairOf(o, 51) == std::pair{"ESP"s, "ENG"s});
}
```

- [ ] **Step 3: Run: `ctest --preset debug -R "Real EURO 2024"` — Expected: PASS**
- [ ] **Step 4: Commit** — `git commit -m "test(tournament): reproduce real EURO 2024 from results"`

# M0 — Fundament (szkielet, `core/`, atrapy) — plan implementacji

> **Dla agentów:** jeśli masz skill `superpowers:subagent-driven-development` (zalecany) lub `superpowers:executing-plans`, użyj go do realizacji planu zadanie po zadaniu. W przeciwnym razie wykonuj zadania po kolei, krok po kroku. Kroki mają checkboxy (`- [ ]`) do odhaczania. Przed startem przeczytaj [AGENTS.md](../../AGENTS.md).

**Cel:** budujący się na Windows i Linux szkielet projektu z zamrożonym kontraktem `core/` i wspólnymi atrapami, na którym trzy osoby mogą od razu pracować równolegle.

**Architektura:** CMake z presetami; każdy moduł to osobna biblioteka w `src/<moduł>/`, dołączana automatycznie, jeśli jej katalog istnieje (żadnych konfliktów w root `CMakeLists.txt`). `core/` zawiera tylko typy, interfejsy, `Rng` i `InputError`. `tests/support/` zawiera atrapy, które pozwalają testować moduły w izolacji.

**Stack:** C++20, CMake ≥ 3.21, Catch2 v3.7.1 (FetchContent), GitHub Actions.

**Spec:** [docs/2026-12-08-euro-sim-design.md](../2026-12-08-euro-sim-design.md) (sekcje 3, 5, 7). Diagramy: [docs/analysis/architecture.md](../analysis/architecture.md).

**Kto:** wszyscy trzej razem (pair/mob programming albo jedna osoba pisze, dwie recenzują). M0 kończy się PR-em zaakceptowanym przez **wszystkie trzy osoby**.

## Global Constraints

- C++20, bez rozszerzeń kompilatora; kompiluje się na MSVC, GCC i Clang.
- CMake ≥ 3.21, `CMakePresets.json` w wersji 3; presety `debug`, `release`, `ci`.
- Ostrzeżenia: `-Wall -Wextra -Wpedantic` (GCC/Clang), `/W4` (MSVC); w presecie `ci` ostrzeżenia = błędy.
- Zależności tylko przez `FetchContent`: Catch2 `v3.7.1` (w M0); CLI11 `v2.4.2` i nlohmann/json `v3.11.3` dodaje Osoba C w swoim planie.
- Namespace `eurosim::<moduł>`, pliki `snake_case`, nagłówki publiczne w `src/<moduł>/include/eurosim/<moduł>/`.
- Losowość wyłącznie przez `eurosim::core::Rng`; zakaz rozkładów z `<random>` (silnik `std::mt19937_64` jest dozwolony — jego algorytm jest ustandaryzowany).
- Commity: Conventional Commits, po angielsku, autorstwa osoby — bez stopek AI.

## Review Focus

1. **Plik CSV z końcami linii CRLF i znacznikiem BOM** (zapisany w Excelu/Notatniku na Windows) — musi się wczytać tak samo jak plik z LF. Test w planie Osoby A (A1); tu: `.editorconfig`/`.gitattributes` nie mogą tego maskować — dodajemy `data/*.csv -text` w `.gitattributes`, żeby test na CRLF był prawdziwy (Task 1).
2. **`Rng::normal(0, 0)`** (drużyna z `volatility = 0`) — ma zwracać dokładnie `0`, nie `NaN`. Test w Task 3.
3. **`Rng::poisson(0)`** — ma zwracać `0` bez pętli nieskończonej. Test w Task 3.
4. **`MatchResult::winner()` wywołane dla meczu rozstrzygniętego karnymi** — zwycięzcą jest drużyna z większą liczbą karnych, mimo remisu w golach. Test w Task 2.
5. **Kolejność `TeamId`** — wszystkie moduły zakładają `teams[i].id == i` oraz `i == groupIndex * 4 + (position - 1)`. `makeTestTeams()` musi to spełniać. Test w Task 5.

---

## Struktura plików (po M0)

```
CMakeLists.txt                     # root: opcje, auto-dołączanie modułów
CMakePresets.json
cmake/Dependencies.cmake           # FetchContent
cmake/Warnings.cmake               # target eurosim_warnings
.gitattributes
.github/workflows/ci.yml
src/core/CMakeLists.txt
src/core/include/eurosim/core/types.hpp        # TeamId, stałe, Stage
src/core/include/eurosim/core/team.hpp         # Team, TeamState
src/core/include/eurosim/core/match.hpp        # PenaltyShootout, MatchResult, MatchContext, stageOfMatch, kTimelineCutoffs
src/core/include/eurosim/core/input_error.hpp
src/core/include/eurosim/core/rng.hpp
src/core/include/eurosim/core/interfaces.hpp   # IMatchSimulator, IRatingUpdater, ITournament, FixedResults, TournamentOutcome
src/core/match.cpp
src/core/rng.cpp
src/core/input_error.cpp
tests/CMakeLists.txt               # auto-dołączanie tests/<moduł>/
tests/core/CMakeLists.txt
tests/core/match_test.cpp
tests/core/rng_test.cpp
tests/support/CMakeLists.txt
tests/support/include/eurosim/testing/test_teams.hpp
tests/support/include/eurosim/testing/scripted_match_simulator.hpp
tests/support/include/eurosim/testing/null_rating_updater.hpp
tests/support/include/eurosim/testing/fake_tournament.hpp
tests/support/test_teams.cpp
tests/support/scripted_match_simulator.cpp
tests/support/fake_tournament.cpp
tests/support/support_test.cpp
```

---

### Task 1: Szkielet budowania i CI

**Files:**
- Create: `CMakeLists.txt`, `CMakePresets.json`, `cmake/Dependencies.cmake`, `cmake/Warnings.cmake`, `.gitattributes`, `.github/workflows/ci.yml`
- Create: `src/core/CMakeLists.txt`, `src/core/input_error.cpp`, `src/core/include/eurosim/core/input_error.hpp`
- Create: `tests/CMakeLists.txt`, `tests/core/CMakeLists.txt`, `tests/core/input_error_test.cpp`

**Interfaces:**
- Produces: target `eurosim_core`; target `eurosim_warnings` (INTERFACE, linkowany przez każdy moduł); funkcja CMake `eurosim_add_test_suite(<moduł> <źródła...> LINKS <targety...>)` tworząca `eurosim_<moduł>_tests` z `catch_discover_tests`, linkowaniem `Catch2::Catch2WithMain` i definicjami `EUROSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data"` oraz `EUROSIM_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"` (katalog `tests/<moduł>/data`). Testy wszystkich osób używają tych makr do ścieżek plików.
- Produces: `class eurosim::core::InputError : public std::runtime_error { InputError(std::string file, int line, std::string message); const std::string& file() const; int line() const; }` — `what()` zwraca `"<file>:<line>: <message>"` (dla `line == 0`: `"<file>: <message>"`).

- [ ] **Step 1: Root `CMakeLists.txt`**

`cmake_minimum_required(VERSION 3.21)`, `project(eurosim LANGUAGES CXX)`, `CMAKE_CXX_STANDARD 20`, `CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`. Opcje: `EUROSIM_BUILD_TESTS` (ON), `EUROSIM_WARNINGS_AS_ERRORS` (OFF). Moduły dołączane pętlą, żeby nikt nie musiał edytować tego pliku:

```cmake
foreach(module IN ITEMS core io model tournament montecarlo report)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/${module}/CMakeLists.txt")
        add_subdirectory(src/${module})
    endif()
endforeach()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/app/CMakeLists.txt")
    add_subdirectory(app)
endif()
if(EUROSIM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
```

`tests/CMakeLists.txt` robi to samo dla `support` (zawsze pierwszy) i `core io model tournament montecarlo report app`, oraz definiuje `eurosim_add_test_suite`.

- [ ] **Step 2: `cmake/Warnings.cmake` i `cmake/Dependencies.cmake`**

`eurosim_warnings`: INTERFACE target; MSVC `/W4 /permissive- /utf-8` (+ `/WX` gdy `EUROSIM_WARNINGS_AS_ERRORS`), pozostałe `-Wall -Wextra -Wpedantic` (+ `-Werror`). Catch2 `v3.7.1` przez `FetchContent_Declare(... GIT_TAG v3.7.1 GIT_SHALLOW TRUE)`, potem `list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)` i `include(Catch)`.

- [ ] **Step 3: `CMakePresets.json` (wersja 3)**

Configure: ukryty `base` (`binaryDir: ${sourceDir}/build/${presetName}`), `debug` (`CMAKE_BUILD_TYPE=Debug`), `release` (`Release`), `ci` (dziedziczy `debug`, `EUROSIM_WARNINGS_AS_ERRORS=ON`). Build i test presety o tych samych nazwach z `"configuration"` ustawionym na `Debug`/`Release` (generatory wielokonfiguracyjne Visual Studio). Test presety: `"output": {"outputOnFailure": true}`.

- [ ] **Step 4: Test `InputError` (pierwszy test w repo)**

```cpp
// tests/core/input_error_test.cpp
TEST_CASE("InputError formats file and line", "[core]") {
    const eurosim::core::InputError error("teams.csv", 7, "unknown group 'X'");
    REQUIRE(std::string(error.what()) == "teams.csv:7: unknown group 'X'");
    REQUIRE(error.file() == "teams.csv");
    REQUIRE(error.line() == 7);
}

TEST_CASE("InputError without line omits the line number", "[core]") {
    const eurosim::core::InputError error("results.csv", 0, "cannot open file");
    REQUIRE(std::string(error.what()) == "results.csv: cannot open file");
}
```

- [ ] **Step 5: Uruchom — ma się nie skompilować / nie przejść**

Run: `cmake --preset debug && cmake --build --preset debug`
Expected: błąd kompilacji — brak `eurosim/core/input_error.hpp`.

- [ ] **Step 6: Zaimplementuj `InputError` w `src/core/include/eurosim/core/input_error.hpp` i `src/core/input_error.cpp`; `src/core/CMakeLists.txt` tworzy `eurosim_core` (`target_include_directories(... PUBLIC include)`, link `eurosim_warnings`)**

- [ ] **Step 7: Uruchom testy**

Run: `cmake --build --preset debug && ctest --preset debug`
Expected: `100% tests passed, 0 tests failed out of 2`

- [ ] **Step 8: `.gitattributes` i CI**

`.gitattributes`: `* text=auto eol=lf`, `*.bat eol=crlf`, `data/*.csv -text`, `tests/**/data/* -text` (pliki testowe CRLF/BOM muszą zostać bajt w bajt).
`.github/workflows/ci.yml`: wyzwalacze `push` na `main` i `pull_request`; job `build` z macierzą `os: [ubuntu-latest, windows-latest]`: checkout → `cmake --preset ci` → `cmake --build --preset ci` → `ctest --preset ci`. Job `format` (ubuntu): `clang-format --dry-run --Werror` na wszystkich `*.hpp *.cpp` w `src/ tests/ app/` (`find … -print0 | xargs -0 -r`).

- [ ] **Step 9: Commit**

```bash
git add CMakeLists.txt CMakePresets.json cmake .gitattributes .github/workflows src/core tests
git commit -m "build: add CMake skeleton, presets, CI and InputError"
```

---

### Task 2: Typy domenowe `core/`

**Files:**
- Create: `src/core/include/eurosim/core/types.hpp`, `team.hpp`, `match.hpp`, `src/core/match.cpp`
- Test: `tests/core/match_test.cpp`

**Interfaces:**
- Produces (dokładnie te nazwy — używają ich wszystkie plany):

```cpp
namespace eurosim::core {
using TeamId = std::uint16_t;   // uint16_t, nie uint8_t: Catch2 i strumienie drukują uint8_t jako znak
inline constexpr int kTeamCount = 24;
inline constexpr int kGroupCount = 6;
inline constexpr int kTeamsPerGroup = 4;
inline constexpr int kGroupMatchCount = 36;
inline constexpr int kMatchCount = 51;
enum class Stage : std::uint8_t { Group, RoundOf16, QuarterFinal, SemiFinal, Final };
[[nodiscard]] constexpr int groupIndex(char group);      // 'A' -> 0 … 'F' -> 5
[[nodiscard]] constexpr char groupLetter(int index);     // 0 -> 'A'

/// Invariant used by every module: teams[i].id == i and i == groupIndex(group) * 4 + (groupPosition - 1).
struct Team { TeamId id; std::string code; std::string name; char group; int groupPosition;
              double elo; bool isHost; double volatility; double penaltySkill; };
struct TeamState { double currentElo; double formOffset; };

struct PenaltyShootout { int goalsA; int goalsB; };
struct MatchResult {
    int matchNumber; Stage stage; TeamId teamA; TeamId teamB; int goalsA; int goalsB;
    bool extraTime = false; std::optional<PenaltyShootout> penalties;
    [[nodiscard]] bool isDraw() const;      // goalsA == goalsB (ignores penalties)
    [[nodiscard]] TeamId winner() const;    // precondition (assert): !isDraw() || penalties
};
struct MatchContext { const Team& a; const Team& b; const TeamState& stateA; const TeamState& stateB;
                      Stage stage; bool knockout; };

[[nodiscard]] Stage stageOfMatch(int matchNumber);   // 1–36 Group, 37–44 R16, 45–48 QF, 49–50 SF, 51 Final; assert 1..51
struct TimelineCutoff { std::string_view label; int lastMatchNumber; };
inline constexpr std::array<TimelineCutoff, 7> kTimelineCutoffs{{
    {"start", 0}, {"MD1", 12}, {"MD2", 24}, {"MD3", 36}, {"R16", 44}, {"QF", 48}, {"SF", 50}}};
}
```

Komentarz przy `kTimelineCutoffs`: numeracja UEFA EURO 2024 jest chronologiczna — mecze 1–12 to 1. kolejka, 13–24 druga, 25–36 trzecia (do potwierdzenia przez Osobę B przy przepisywaniu terminarza).

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Winner of a decided match is the team with more goals", "[core]") {
    MatchResult r{.matchNumber = 37, .stage = Stage::RoundOf16, .teamA = 3, .teamB = 9, .goalsA = 0, .goalsB = 2};
    REQUIRE(r.winner() == 9);
}
TEST_CASE("Winner after a penalty shoot-out is decided by penalties", "[core]") {
    MatchResult r{.matchNumber = 45, .stage = Stage::QuarterFinal, .teamA = 4, .teamB = 12,
                  .goalsA = 1, .goalsB = 1, .extraTime = true, .penalties = PenaltyShootout{3, 5}};
    REQUIRE(r.isDraw());
    REQUIRE(r.winner() == 12);
}
TEST_CASE("Stage is derived from the UEFA match number", "[core]") {
    REQUIRE(stageOfMatch(1) == Stage::Group);       REQUIRE(stageOfMatch(36) == Stage::Group);
    REQUIRE(stageOfMatch(37) == Stage::RoundOf16);  REQUIRE(stageOfMatch(44) == Stage::RoundOf16);
    REQUIRE(stageOfMatch(45) == Stage::QuarterFinal); REQUIRE(stageOfMatch(48) == Stage::QuarterFinal);
    REQUIRE(stageOfMatch(49) == Stage::SemiFinal);  REQUIRE(stageOfMatch(50) == Stage::SemiFinal);
    REQUIRE(stageOfMatch(51) == Stage::Final);
}
TEST_CASE("Group letters and indices map both ways", "[core]") {
    REQUIRE(groupIndex('A') == 0); REQUIRE(groupIndex('F') == 5);
    REQUIRE(groupLetter(0) == 'A'); REQUIRE(groupLetter(5) == 'F');
}
```

- [ ] **Step 2: Uruchom — FAIL (brak nagłówków)**

Run: `cmake --build --preset debug`
Expected: błąd kompilacji `eurosim/core/match.hpp: No such file`.

- [ ] **Step 3: Zaimplementuj nagłówki i `match.cpp` (komentarze `///` przy każdym typie, jak w AGENTS.md 4.8)**

- [ ] **Step 4: Testy przechodzą**

Run: `cmake --build --preset debug && ctest --preset debug -R "Winner|Stage|Group letters"`
Expected: wszystkie PASS.

- [ ] **Step 5: Commit**

```bash
git add src/core tests/core
git commit -m "feat(core): add domain types for teams and matches"
```

---

### Task 3: `Rng` — deterministyczny generator z własnymi rozkładami

**Files:**
- Create: `src/core/include/eurosim/core/rng.hpp`, `src/core/rng.cpp`
- Test: `tests/core/rng_test.cpp`

**Interfaces:**
- Produces:

```cpp
namespace eurosim::core {
class Rng {
public:
    explicit Rng(std::uint64_t seed);
    [[nodiscard]] std::uint64_t nextU64();
    [[nodiscard]] double uniform01();                     // [0, 1), 53 bity: (nextU64() >> 11) * 0x1.0p-53
    [[nodiscard]] bool bernoulli(double p);               // uniform01() < p
    [[nodiscard]] int poisson(double lambda);             // Knuth; assert 0 <= lambda <= 30
    [[nodiscard]] double normal(double mean, double sd);  // Box–Muller bez cache'owania drugiej wartości
private:
    std::mt19937_64 engine_;
};
[[nodiscard]] std::uint64_t splitMix64(std::uint64_t x);   // jeden krok mieszania SplitMix64
[[nodiscard]] std::uint64_t chunkSeed(std::uint64_t seed, std::uint64_t chunkIndex);  // splitMix64(seed ^ splitMix64(chunkIndex))
}
```

Box–Muller: `u1 = 1.0 - uniform01()` (przedział (0, 1], żeby `log(u1)` było skończone), `u2 = uniform01()`, wynik `mean + sd * sqrt(-2 ln u1) * cos(2π u2)`; przy `sd == 0` zwróć `mean` bez losowania. Poisson: `L = exp(-λ)`, `k = 0`, `p = 1`; powtarzaj `++k; p *= uniform01()` dopóki `p > L`; zwróć `k - 1`; przy `λ == 0` zwróć `0`.

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Same seed gives the same sequence", "[core][rng]") {
    Rng a(42), b(42);
    for (int i = 0; i < 1000; ++i) REQUIRE(a.nextU64() == b.nextU64());
}
TEST_CASE("Different chunk seeds differ", "[core][rng]") {
    REQUIRE(chunkSeed(42, 0) != chunkSeed(42, 1));
    REQUIRE(chunkSeed(42, 0) != chunkSeed(43, 0));
}
TEST_CASE("uniform01 stays in [0, 1)", "[core][rng]") {
    Rng rng(1);
    for (int i = 0; i < 100000; ++i) { double u = rng.uniform01(); REQUIRE(u >= 0.0); REQUIRE(u < 1.0); }
}
TEST_CASE("Poisson sample mean matches lambda", "[core][rng]") {
    Rng rng(7);
    for (double lambda : {0.5, 1.3, 3.0}) {
        double sum = 0; const int n = 1'000'000;
        for (int i = 0; i < n; ++i) sum += rng.poisson(lambda);
        REQUIRE_THAT(sum / n, Catch::Matchers::WithinRel(lambda, 0.01));
    }
}
TEST_CASE("Poisson with zero lambda returns zero", "[core][rng]") {
    Rng rng(3); REQUIRE(rng.poisson(0.0) == 0);
}
TEST_CASE("Normal sample has requested mean and deviation", "[core][rng]") {
    Rng rng(11); const int n = 1'000'000; double sum = 0, sq = 0;
    for (int i = 0; i < n; ++i) { double x = rng.normal(10.0, 40.0); sum += x; sq += x * x; }
    double mean = sum / n, sd = std::sqrt(sq / n - mean * mean);
    REQUIRE_THAT(mean, Catch::Matchers::WithinAbs(10.0, 0.2));
    REQUIRE_THAT(sd, Catch::Matchers::WithinRel(40.0, 0.01));
}
TEST_CASE("Normal with zero deviation returns the mean exactly", "[core][rng]") {
    Rng rng(5); REQUIRE(rng.normal(0.0, 0.0) == 0.0);
}
```

- [ ] **Step 2: Uruchom — FAIL (brak `rng.hpp`)**

Run: `cmake --build --preset debug`
Expected: błąd kompilacji.

- [ ] **Step 3: Zaimplementuj `Rng`, `splitMix64`, `chunkSeed` (stałe SplitMix64: `0x9E3779B97F4A7C15`, `0xBF58476D1CE4E5B9`, `0x94D049BB133111EB`, przesunięcia 30/27/31)**

- [ ] **Step 4: Testy przechodzą**

Run: `cmake --build --preset debug && ctest --preset debug -R "seed|uniform01|Poisson|Normal"`
Expected: wszystkie PASS.

- [ ] **Step 5: Commit**

```bash
git add src/core tests/core
git commit -m "feat(core): add deterministic Rng with portable distributions"
```

---

### Task 4: Interfejsy `core/` (kontrakt między modułami)

**Files:**
- Create: `src/core/include/eurosim/core/interfaces.hpp`
- Test: `tests/core/interfaces_test.cpp`

**Interfaces:**
- Consumes: Task 2, Task 3.
- Produces:

```cpp
namespace eurosim::core {
class IMatchSimulator {
public:
    virtual ~IMatchSimulator() = default;
    /// Simulates one match. Must be thread-safe (const, no mutable state).
    [[nodiscard]] virtual MatchResult play(const MatchContext& context, int matchNumber, Rng& rng) const = 0;
};
class IRatingUpdater {
public:
    virtual ~IRatingUpdater() = default;
    [[nodiscard]] virtual TeamState initialState(const Team& team, Rng& rng) const = 0;
    virtual void update(const MatchResult& result, const Team& a, const Team& b,
                        TeamState& stateA, TeamState& stateB) const = 0;
};
struct FixedResults { std::map<int, MatchResult> byMatchNumber; };
struct TournamentOutcome {
    std::array<std::array<TeamId, kTeamsPerGroup>, kGroupCount> groupStandings{};  // [group][place-1]
    std::array<TeamId, 4> qualifiedThirds{};          // ordered by third-place ranking
    std::vector<MatchResult> matches;                 // all played matches, ascending matchNumber
    std::array<Stage, kTeamCount> reached{};          // furthest stage per TeamId (Group = out in groups)
    TeamId champion = 0;
};
class ITournament {
public:
    virtual ~ITournament() = default;
    /// Throws InputError if the fixed results are inconsistent with the format.
    virtual void validate(const FixedResults& fixed) const = 0;
    [[nodiscard]] virtual TournamentOutcome run(const FixedResults& fixed, Rng& rng) const = 0;
};
}
```

- [ ] **Step 1: Test kompilacyjny kontraktu**

```cpp
// Minimal implementations prove the interfaces are implementable and usable through base references.
struct AlwaysHomeWin final : IMatchSimulator {
    MatchResult play(const MatchContext& c, int n, Rng&) const override {
        return {.matchNumber = n, .stage = c.stage, .teamA = c.a.id, .teamB = c.b.id, .goalsA = 1, .goalsB = 0};
    }
};
TEST_CASE("Match simulator is usable through the interface", "[core]") {
    Team a{.id = 0, .code = "AAA"}, b{.id = 1, .code = "BBB"};
    TeamState s{1500.0, 0.0};
    Rng rng(1);
    const IMatchSimulator& sim = AlwaysHomeWin{};
    MatchResult r = sim.play(MatchContext{a, b, s, s, Stage::Group, false}, 1, rng);
    REQUIRE(r.winner() == 0);
}
```

- [ ] **Step 2: Uruchom — FAIL (brak `interfaces.hpp`)**
- [ ] **Step 3: Dodaj `interfaces.hpp` z komentarzami `///` (w tym wymaganie bezpieczeństwa wątkowego)**
- [ ] **Step 4: Run: `cmake --build --preset debug && ctest --preset debug` — Expected: wszystkie PASS**
- [ ] **Step 5: Commit**

```bash
git add src/core tests/core
git commit -m "feat(core): add module interfaces and tournament outcome"
```

---

### Task 5: Atrapy w `tests/support/`

**Files:**
- Create: pliki `tests/support/*` z listy struktury
- Test: `tests/support/support_test.cpp` (dołączony do zestawu `eurosim_support_tests`)

**Interfaces:**
- Consumes: Task 2–4.
- Produces (target `eurosim_test_support`, namespace `eurosim::testing`):

```cpp
/// 24 teams of UEFA EURO 2024 in draw order (A1 GER … F4 CZE), id = group*4 + position-1,
/// elo = 2000 - 10 * id (distinct, descending), GER is host, volatility 0, penaltySkill 0.
[[nodiscard]] std::vector<core::Team> makeTestTeams();

struct ScriptedScore { int goalsA; int goalsB; bool extraTime = false; std::optional<core::PenaltyShootout> penalties; };
/// Returns scripted scores by match number; unscripted matches: team with higher
/// (currentElo + formOffset) wins 1–0; equal strength → 0–0, or in knockout 1–1 a.e.t. and 5–4 on penalties for team A.
class ScriptedMatchSimulator final : public core::IMatchSimulator {
public:
    explicit ScriptedMatchSimulator(std::map<int, ScriptedScore> byMatchNumber = {});
    [[nodiscard]] core::MatchResult play(const core::MatchContext&, int matchNumber, core::Rng&) const override;
};

/// initialState = {team.elo, 0.0}; update does nothing.
class NullRatingUpdater final : public core::IRatingUpdater { … };

/// Produces a structurally valid random outcome without real football rules:
/// each group order is a random permutation; thirds of groups A–D qualify;
/// R16 pairs qualifiers in a fixed order, every knockout match is won 1–0 by a random side.
/// `matches` contains only matches 37–51. validate() accepts everything.
class FakeTournament final : public core::ITournament {
public:
    explicit FakeTournament(std::vector<core::Team> teams);
    void validate(const core::FixedResults&) const override;
    [[nodiscard]] core::TournamentOutcome run(const core::FixedResults&, core::Rng&) const override;
};
```

Kody drużyn w `makeTestTeams()` (kolejność losowania): A: GER SCO HUN SUI; B: ESP CRO ITA ALB; C: SVN DEN SRB ENG; D: POL NED AUT FRA; E: BEL SVK ROU UKR; F: TUR GEO POR CZE.

- [ ] **Step 1: Testy atrap**

```cpp
TEST_CASE("Test teams follow the id invariant", "[support]") {
    auto teams = testing::makeTestTeams();
    REQUIRE(teams.size() == 24);
    for (std::size_t i = 0; i < teams.size(); ++i) {
        REQUIRE(teams[i].id == i);
        REQUIRE(core::groupIndex(teams[i].group) * 4 + teams[i].groupPosition - 1 == static_cast<int>(i));
    }
    REQUIRE(teams[0].code == "GER"); REQUIRE(teams[0].isHost);
    REQUIRE(teams[9].code == "DEN"); REQUIRE(teams[23].code == "CZE");
}
TEST_CASE("Scripted simulator returns the scripted score", "[support]") {
    auto teams = testing::makeTestTeams(); core::TeamState s{1500, 0}; core::Rng rng(1);
    testing::ScriptedMatchSimulator sim({{1, {5, 1}}});
    auto r = sim.play({teams[0], teams[1], s, s, core::Stage::Group, false}, 1, rng);
    REQUIRE(r.goalsA == 5); REQUIRE(r.goalsB == 1); REQUIRE(r.teamA == 0); REQUIRE(r.teamB == 1);
}
TEST_CASE("Unscripted knockout between equal teams goes to penalties", "[support]") {
    auto teams = testing::makeTestTeams(); core::TeamState s{1500, 0}; core::Rng rng(1);
    testing::ScriptedMatchSimulator sim;
    auto r = sim.play({teams[0], teams[1], s, s, core::Stage::RoundOf16, true}, 37, rng);
    REQUIRE(r.extraTime); REQUIRE(r.penalties.has_value()); REQUIRE(r.winner() == 0);
}
TEST_CASE("Fake tournament outcome is structurally valid", "[support]") {
    testing::FakeTournament t(testing::makeTestTeams()); core::Rng rng(9);
    auto o = t.run({}, rng);
    int inR16 = 0;
    for (auto stage : o.reached) if (stage != core::Stage::Group) ++inR16;
    REQUIRE(inR16 == 16);
    REQUIRE(o.reached[o.champion] == core::Stage::Final);
    REQUIRE(o.matches.size() == 15);
    REQUIRE(o.matches.back().matchNumber == 51);
}
```

- [ ] **Step 2: Uruchom — FAIL (brak atrap)**
- [ ] **Step 3: Zaimplementuj atrapy (`FakeTournament` losuje permutacje Fisherem–Yatesem przez `rng.nextU64() % n`)**
- [ ] **Step 4: Run: `cmake --build --preset debug && ctest --preset debug` — Expected: wszystkie PASS**
- [ ] **Step 5: Commit**

```bash
git add tests/support tests/CMakeLists.txt
git commit -m "test(support): add scripted simulator, null updater and fake tournament"
```

---

### Task 6: Zamrożenie kontraktu

- [ ] **Step 1:** Run: `cmake --preset ci && cmake --build --preset ci && ctest --preset ci` lokalnie — Expected: 0 ostrzeżeń, wszystkie testy PASS.
- [ ] **Step 2:** Zaktualizuj `docs/analysis/architecture.md` (diagram klas `core/`), jeśli nazwy z Tasków 2–5 różnią się od diagramu (np. `TeamId = uint16_t`, `kTimelineCutoffs`, `stageOfMatch`). Run: `python tools/render_diagrams.py`.
- [ ] **Step 3:** Otwórz PR `build/m0-foundation` → `main`. Wymagane akceptacje: **Osoba A, B i C**. CI zielone na Ubuntu i Windows.
- [ ] **Step 4:** Po merge'u każda osoba tworzy swoją gałąź z `main` i przechodzi do swojego planu.

# Osoba C — Monte Carlo (`montecarlo/`), raporty (`report/`), CLI (`app/`) — plan implementacji

> **Dla agentów:** jeśli masz skill `superpowers:subagent-driven-development` (zalecany) lub `superpowers:executing-plans`, użyj go do realizacji planu zadanie po zadaniu. W przeciwnym razie wykonuj zadania po kolei. Kroki mają checkboxy (`- [ ]`). Przed startem przeczytaj [AGENTS.md](../../AGENTS.md). **Warunek startu: M0 zmergowany do `main`.**

**Cel:** wielowątkowe, deterministyczne Monte Carlo nad `core::ITournament`, statystyki z przedziałami ufności, oś czasu szans, raporty (konsola, CSV, JSON) i program `eurosim` spinający wszystkie moduły.

**Architektura:** `eurosim_montecarlo` zależy tylko od `eurosim_core` (zna `ITournament`, nie zna regulaminu). Praca dzielona na paczki o stałym rozmiarze; ziarno należy do paczki (`core::chunkSeed`), więc wynik nie zależy od liczby wątków. `eurosim_report` zależy od `montecarlo` i `core`. `app/` to jedyne miejsce, które zna konkretne klasy wszystkich modułów i je łączy.

**Stack:** C++20 (`std::jthread`, `std::atomic`, `std::exception_ptr`), Catch2 v3, CLI11 v2.4.2, nlohmann/json v3.11.3.

**Spec:** [docs/2026-12-08-euro-sim-design.md](../2026-12-08-euro-sim-design.md) — sekcje 6.6–6.9, 8. Diagramy: [flows.md §1, §2, §8](../analysis/flows.md), [architecture.md §6–7](../analysis/architecture.md).

## Global Constraints

- Wszystko z [M0 — Global Constraints](2026-12-08-m0-foundation.md#global-constraints).
- Determinizm (NFR-01): ten sam `seed` i `runs` → identyczne `Stats` dla dowolnej liczby wątków (na tej samej platformie). Paczka `i` używa `core::Rng(core::chunkSeed(seed, i))`.
- Domyślnie: `runs = 100000`, `chunkSize = 1000`, `threads = 0` (= `std::thread::hardware_concurrency()`, min. 1).
- Przedział ufności 95%: `p ± 1.96 · sqrt(p(1−p)/N)`, obcięty do [0, 1].
- Punkty kontrolne osi czasu: `core::kTimelineCutoffs` (start, MD1 = 12, MD2 = 24, MD3 = 36, R16 = 44, QF = 48, SF = 50).
- CLI (spec 6.9): `--teams` (wymagane), `--runs`, `--threads`, `--seed`, `--model poisson|quarter`, `--config`, `--results`, `--timeline`, `--static-elo`, `--team`, `--out`, `--single`, `--verbose`.
- Kody wyjścia: 0 sukces; 2 błąd danych (`core::InputError`); kod CLI11 dla złych argumentów.
- Liczby w CSV/JSON: kropka dziesiętna niezależnie od locale systemu (Windows z polskim locale!).

## Review Focus

1. **`--runs` niepodzielne przez rozmiar paczki i mniejsze niż liczba wątków** (np. `--runs 1500 --threads 8`) — dokładnie `runs` przebiegów, nic nie wisi. Test w C2.
2. **Wyjątek w wątku roboczym** (np. niespójny scenariusz wykryty dopiero w `run`) — program kończy się błędem, nie zawiesza się i nie kończy przez `std::terminate`. Test w C2.
3. **Katalog `--out`, który nie istnieje** (`--out results/today`) — zostaje utworzony. Test w C5.
4. **Polskie locale systemu** (przecinek dziesiętny) — CSV i JSON nadal z kropką. Test w C5 (strumień z `std::locale("")` nie wpływa na wynik; zapis przez `std::to_chars`).
5. **Plik wyników ze wszystkimi 51 meczami** — `P(mistrz) = 100%` dla zwycięzcy, oś czasu ma 7 punktów, nic nie dzieli przez zero. Test w C6.

---

## Struktura plików

```
src/montecarlo/CMakeLists.txt
src/montecarlo/include/eurosim/montecarlo/stats.hpp      # Estimate, estimate(), Stats
src/montecarlo/include/eurosim/montecarlo/runner.hpp     # RunnerOptions, Runner
src/montecarlo/include/eurosim/montecarlo/timeline.hpp   # Checkpoint, timelineCheckpoints, resultsUpTo, runTimeline
src/montecarlo/stats.cpp, runner.cpp, timeline.cpp
src/report/CMakeLists.txt
src/report/include/eurosim/report/console_report.hpp
src/report/include/eurosim/report/csv_report.hpp
src/report/include/eurosim/report/json_report.hpp
src/report/console_report.cpp, csv_report.cpp, json_report.cpp, number_format.hpp (prywatny)
app/CMakeLists.txt
app/cli.hpp, app/cli.cpp           # CliOptions, configureCli
app/app.hpp, app/app.cpp           # runApp — składanie obiektów
app/main.cpp
tests/montecarlo/*_test.cpp, tests/report/*_test.cpp, tests/app/*_test.cpp
```

---

### Task C1: `Stats` i `Estimate`

**Files:**
- Create: `src/montecarlo/CMakeLists.txt`, `stats.hpp`, `stats.cpp`
- Test: `tests/montecarlo/CMakeLists.txt`, `tests/montecarlo/stats_test.cpp`

**Interfaces:**
- Consumes: `core::TournamentOutcome`, `core::Stage`, `core::TeamId` (M0); `testing::FakeTournament` w testach.
- Produces:

```cpp
namespace eurosim::montecarlo {
struct Estimate { double p; double ciLow; double ciHigh; };
[[nodiscard]] Estimate estimate(std::int64_t count, std::int64_t runs);   // runs > 0 (assert)

class Stats {
public:
    void record(const core::TournamentOutcome& outcome);
    void merge(const Stats& other);
    [[nodiscard]] std::int64_t runs() const;
    [[nodiscard]] std::int64_t reachedCount(core::TeamId team, core::Stage stage) const;  // reached AT LEAST stage; Group == runs()
    [[nodiscard]] std::int64_t championCount(core::TeamId team) const;
    [[nodiscard]] std::int64_t groupPositionCount(core::TeamId team, int place) const;     // place 1..4
    [[nodiscard]] std::int64_t advancedAsThirdCount(core::TeamId team) const;
    [[nodiscard]] const std::map<std::pair<core::TeamId, core::TeamId>, std::int64_t>& finals() const;  // key = (min, max)
    [[nodiscard]] std::int64_t roundOf16OpponentCount(core::TeamId team, core::TeamId opponent) const;
    bool operator==(const Stats&) const = default;
};
}
```

Liczniki trzymaj w `std::array` (24 × 5 etapów, 24 × 4 miejsca, 24 × 24 rywali) — zero alokacji w `record` poza mapą finałów.

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Estimate gives proportion and 95% interval", "[montecarlo][stats]") {
    auto e = montecarlo::estimate(50, 100);
    REQUIRE(e.p == 0.5);
    REQUIRE_THAT(e.ciLow, Catch::Matchers::WithinAbs(0.402, 1e-12));
    REQUIRE_THAT(e.ciHigh, Catch::Matchers::WithinAbs(0.598, 1e-12));
    REQUIRE(montecarlo::estimate(0, 100).ciLow == 0.0);
    REQUIRE(montecarlo::estimate(100, 100).ciHigh == 1.0);
}
TEST_CASE("Recording one outcome produces consistent counts", "[montecarlo][stats]") {
    testing::FakeTournament t(testing::makeTestTeams()); core::Rng rng(3);
    auto o = t.run({}, rng);
    montecarlo::Stats s; s.record(o);
    std::int64_t champions = 0, inR16 = 0, firstPlaces = 0;
    for (core::TeamId id = 0; id < 24; ++id) {
        champions += s.championCount(id);
        inR16 += s.reachedCount(id, core::Stage::RoundOf16);
        firstPlaces += s.groupPositionCount(id, 1);
        REQUIRE(s.reachedCount(id, core::Stage::Group) == 1);
    }
    REQUIRE(champions == 1); REQUIRE(inR16 == 16); REQUIRE(firstPlaces == 6);
    REQUIRE(s.reachedCount(o.champion, core::Stage::Final) == 1);
    REQUIRE(s.finals().size() == 1);
}
TEST_CASE("Merging equals recording everything in one Stats", "[montecarlo][stats]") {
    /* a.record(o1); b.record(o2); c.record(o1); c.record(o2); a.merge(b); REQUIRE(a == c); */
}
TEST_CASE("Round of 16 opponents are counted both ways", "[montecarlo][stats]") {
    /* for match 37 in outcome: roundOf16OpponentCount(A, B) == 1 and (B, A) == 1 */
}
```

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "\[stats\]|Estimate|Recording|Merging|Round of 16 opponents"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(montecarlo): add statistics with confidence intervals"`

---

### Task C2: `Runner` — wątki, paczki, determinizm, wyjątki

**Files:**
- Create: `src/montecarlo/include/eurosim/montecarlo/runner.hpp`, `src/montecarlo/runner.cpp`
- Test: `tests/montecarlo/runner_test.cpp`

**Interfaces:**
- Consumes: C1, `core::ITournament`, `core::chunkSeed`.
- Produces:

```cpp
namespace eurosim::montecarlo {
struct RunnerOptions { std::int64_t runs = 100000; int threads = 0; std::uint64_t seed = 0; std::int64_t chunkSize = 1000; };
class Runner {
public:
    Runner(const core::ITournament& tournament, RunnerOptions options);
    /// Calls tournament.validate(fixed) once, then runs options.runs tournaments.
    /// Rethrows the first exception thrown by any worker after all workers stopped.
    [[nodiscard]] Stats run(const core::FixedResults& fixed) const;
    [[nodiscard]] const RunnerOptions& options() const;
};
}
```

Algorytm: `chunks = ceil(runs / chunkSize)`; `std::atomic<std::int64_t> next{0}`, `std::atomic<bool> failed{false}`; każdy z `min(threads, chunks)` wątków (`std::jthread`) w pętli bierze `i = next++`, kończy gdy `i >= chunks || failed`; paczka `i` ma `Rng(chunkSeed(seed, i))` i `min(chunkSize, runs − i·chunkSize)` przebiegów → `Stats` paczki zapisane w `std::vector<Stats> perChunk(chunks)` pod indeksem `i`. Na końcu suma `perChunk` w kolejności indeksów. Wyjątek: pierwszy zapisany do `std::exception_ptr` (pod mutexem), `failed = true`, po `join` → `std::rethrow_exception`.

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Results do not depend on the number of threads", "[montecarlo][determinism]") {
    testing::FakeTournament t(testing::makeTestTeams());
    auto one = montecarlo::Runner(t, {.runs = 10000, .threads = 1, .seed = 42}).run({});
    auto eight = montecarlo::Runner(t, {.runs = 10000, .threads = 8, .seed = 42}).run({});
    REQUIRE(one == eight);
}
TEST_CASE("Different seeds give different results", "[montecarlo][determinism]") { /* seed 1 vs 2: Stats differ */ }
TEST_CASE("Run count is exact for uneven chunks and many threads", "[montecarlo]") {
    for (auto [runs, threads] : {std::pair{10500L, 4}, std::pair{1500L, 8}, std::pair{1L, 0}}) {
        auto s = montecarlo::Runner(t, {.runs = runs, .threads = threads, .seed = 7}).run({});
        REQUIRE(s.runs() == runs);
    }
}
TEST_CASE("Worker exception reaches the caller", "[montecarlo]") {
    /* test-local tournament whose run() throws std::runtime_error("boom") -> REQUIRE_THROWS_WITH(runner.run({}), "boom") */
}
TEST_CASE("Validation runs once before any tournament", "[montecarlo]") {
    /* test-local tournament: validate() throws core::InputError; run() fails the test if called -> REQUIRE_THROWS_AS(..., core::InputError) */
}
TEST_CASE("Fixed results are passed to every tournament run", "[montecarlo]") { /* spy checks fixed.byMatchNumber.size() */ }
```

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "\[montecarlo\]"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(montecarlo): add deterministic multithreaded runner"`

---

### Task C3: Oś czasu

**Files:**
- Create: `src/montecarlo/include/eurosim/montecarlo/timeline.hpp`, `src/montecarlo/timeline.cpp`
- Test: `tests/montecarlo/timeline_test.cpp`

**Interfaces:**
- Produces:

```cpp
namespace eurosim::montecarlo {
struct Checkpoint { std::string label; int lastMatchNumber; };
/// Cutoffs from core::kTimelineCutoffs whose matches 1..lastMatchNumber are ALL present in `all`.
[[nodiscard]] std::vector<Checkpoint> timelineCheckpoints(const core::FixedResults& all);
[[nodiscard]] core::FixedResults resultsUpTo(const core::FixedResults& all, int lastMatchNumber);
struct TimelinePoint { Checkpoint checkpoint; Stats stats; };
/// One Runner::run per checkpoint, each with the same RunnerOptions (same seed).
[[nodiscard]] std::vector<TimelinePoint> runTimeline(const Runner& runner, const core::FixedResults& all);
}
```

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Checkpoints stop at the first incomplete matchday", "[montecarlo][timeline]") {
    REQUIRE(labels(timelineCheckpoints(fixedRange(1, 24))) == std::vector<std::string>{"start", "MD1", "MD2"});
    REQUIRE(labels(timelineCheckpoints(fixedRange(1, 51))).size() == 7);
    auto gap = fixedRange(1, 12); gap.byMatchNumber.emplace(30, dummyResult(30));
    REQUIRE(labels(timelineCheckpoints(gap)) == std::vector<std::string>{"start", "MD1"});
    REQUIRE(labels(timelineCheckpoints({})) == std::vector<std::string>{"start"});
}
TEST_CASE("resultsUpTo keeps only matches up to the cutoff", "[montecarlo][timeline]") {
    REQUIRE(resultsUpTo(fixedRange(1, 51), 36).byMatchNumber.size() == 36);
}
TEST_CASE("Timeline runs one simulation per checkpoint", "[montecarlo][timeline]") {
    /* FakeTournament, runs 1000: result size == checkpoints size, each stats.runs() == 1000 */
}
```

`fixedRange(a, b)` / `dummyResult(n)` — helpery w teście (wyniki 1–0, `stage = core::stageOfMatch(n)`, w KO bez remisów).

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "timeline|Checkpoints|resultsUpTo"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(montecarlo): add probability timeline"`

---

### Task C4: Raport w konsoli

**Files:**
- Create: `src/report/CMakeLists.txt`, `console_report.hpp`, `console_report.cpp`
- Test: `tests/report/CMakeLists.txt`, `tests/report/console_report_test.cpp`

**Interfaces:**
- Produces:

```cpp
namespace eurosim::report {
/// Table sorted by P(champion) desc, then code: CODE GRP ELO R16 QF SF FINAL WIN (±CI), percentages with 1 decimal.
void printSummary(std::ostream& out, const montecarlo::Stats& stats, std::span<const core::Team> teams);
/// Per group: 4×4 matrix of P(place) + P(advance as third).
void printGroups(std::ostream& out, const montecarlo::Stats& stats, std::span<const core::Team> teams);
void printTopFinals(std::ostream& out, const montecarlo::Stats& stats, std::span<const core::Team> teams, int count = 5);
void printRoundOf16Opponents(std::ostream& out, const montecarlo::Stats& stats,
                             std::span<const core::Team> teams, core::TeamId team, int count = 5);
/// All 51 matches ("M37 R16  GER 2-1 DEN a.e.t., pens 5-4"), final group tables, champion.
void printSingleTournament(std::ostream& out, const core::TournamentOutcome& outcome, std::span<const core::Team> teams);
}
```

- [ ] **Step 1: Testy** (Stats z `Runner` + `FakeTournament`, 2000 przebiegów)

```cpp
TEST_CASE("Summary lists all teams sorted by title chance", "[report]") {
    std::ostringstream out; report::printSummary(out, stats, teams);
    auto codes = codesInOrderOfAppearance(out.str(), teams);
    REQUIRE(codes.size() == 24);
    REQUIRE(std::ranges::is_sorted(codes, std::greater{}, [&](auto id) { return stats.championCount(id); }));
}
TEST_CASE("Top finals show at most the requested number of pairs", "[report]") { /* count = 3 -> 3 lines with " - " */ }
TEST_CASE("Single tournament printout contains every played match", "[report]") {
    /* FakeTournament outcome (matches 37–51): for each m in outcome.matches the text contains "M<m.matchNumber> " and the champion's code */
}
```

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "\[report\]"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(report): add console report"`

---

### Task C5: Raporty CSV (w tym oś czasu)

**Files:**
- Create: `src/report/include/eurosim/report/csv_report.hpp`, `src/report/csv_report.cpp`, `src/report/number_format.hpp`
- Test: `tests/report/csv_report_test.cpp`

**Interfaces:**
- Produces:

```cpp
namespace eurosim::report {
/// Creates `dir` if needed; writes stages.csv, group_positions.csv, finals.csv, r16_opponents.csv.
void writeCsvReports(const std::filesystem::path& dir, const montecarlo::Stats& stats, std::span<const core::Team> teams);
void writeTimelineCsv(const std::filesystem::path& dir, std::span<const montecarlo::TimelinePoint> points,
                      std::span<const core::Team> teams);   // timeline.csv
}
```

Nagłówki (dokładnie):
- `stages.csv`: `code,name,group,elo,p_r16,p_qf,p_sf,p_final,p_champion,p_champion_ci_low,p_champion_ci_high`
- `group_positions.csv`: `code,group,p_1,p_2,p_3,p_4,p_advance_as_third`
- `finals.csv`: `team_a,team_b,count,probability` (malejąco po `count`)
- `r16_opponents.csv`: `team,opponent,count,probability` (tylko `count > 0`)
- `timeline.csv`: `checkpoint,code,p_r16,p_champion`

Liczby: 6 miejsc po przecinku przez `std::to_chars` (niezależne od locale).

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("CSV reports are written with exact headers", "[report][csv]") {
    auto dir = uniqueTempDir() / "nested" / "out";      // does not exist yet
    report::writeCsvReports(dir, stats, teams);
    REQUIRE(firstLine(dir / "stages.csv") == "code,name,group,elo,p_r16,p_qf,p_sf,p_final,p_champion,p_champion_ci_low,p_champion_ci_high");
    REQUIRE(lineCount(dir / "stages.csv") == 25);
    REQUIRE_THAT(sumColumn(dir / "stages.csv", "p_champion"), Catch::Matchers::WithinAbs(1.0, 1e-5));
}
TEST_CASE("CSV numbers use a dot regardless of the global locale", "[report][csv]") {
    /* set std::locale::global to one with comma decimal if available (try "pl_PL.UTF-8", "Polish_Poland.1250"; SKIP if none);
       file contains "0." and no "0," inside numeric fields */
}
TEST_CASE("Timeline CSV has one row per team per checkpoint", "[report][csv]") { /* 3 checkpoints -> 1 + 72 lines */ }
```

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "\[csv\]"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(report): add CSV reports"`

---

### Task C6 (M2, po A i B): Program `eurosim`

**Files:**
- Modify: `cmake/Dependencies.cmake` (CLI11 `v2.4.2` przez FetchContent)
- Create: `app/CMakeLists.txt` (`eurosim_app_lib` = `cli.cpp` + `app.cpp`; `eurosim` = `main.cpp`), `app/cli.hpp`, `app/cli.cpp`, `app/app.hpp`, `app/app.cpp`, `app/main.cpp`
- Test: `tests/app/CMakeLists.txt`, `tests/app/cli_test.cpp`, `tests/app/app_test.cpp`

**Interfaces:**
- Consumes: wszystko — `io::readTeams/readResults/readConfig/indexByCode`, `model::ModelParams::fromConfig`, `model::PoissonMatchModel`, `model::QuarterHourMatchModel`, `model::EloRatingUpdater`, `tournament::Euro24Tournament`, `montecarlo::Runner`, `montecarlo::runTimeline`, `report::*`.
- Produces:

```cpp
namespace eurosim::app {
struct CliOptions {
    std::filesystem::path teamsPath; std::int64_t runs = 100000; int threads = 0;
    std::optional<std::uint64_t> seed; std::string model = "poisson";
    std::optional<std::filesystem::path> configPath, resultsPath, outDir;
    bool timeline = false, staticElo = false, single = false, verbose = false;
    std::optional<std::string> team;
};
void configureCli(CLI::App& app, CliOptions& options);   // validators: model ∈ {poisson, quarter}, runs >= 1, threads >= 0
/// Wires modules and runs. Returns 0, or 2 after printing InputError to `err`.
/// Missing seed: drawn once from std::random_device and printed as "seed: <n>".
/// --static-elo sets ModelParams::dynamicElo = false. --single: one run with Rng(seed), printSingleTournament.
/// Files (CSV, JSON, timeline.csv) only when --out is given.
int runApp(const CliOptions& options, std::ostream& out, std::ostream& err);
}
```

`main.cpp`: `CLI::App app{"EuroSim — UEFA EURO simulator"}; CliOptions o; configureCli(app, o); CLI11_PARSE(app, argc, argv); return runApp(o, std::cout, std::cerr);`

- [ ] **Step 1: Testy CLI**

```cpp
TEST_CASE("CLI parses all options", "[app]") {
    CLI::App app; app::CliOptions o; app::configureCli(app, o);
    app.parse("--teams t.csv --runs 500 --threads 2 --seed 9 --model quarter --static-elo --team POL --out o", false);
    REQUIRE(o.runs == 500); REQUIRE(o.seed == 9u); REQUIRE(o.model == "quarter"); REQUIRE(o.staticElo);
    REQUIRE(o.team == "POL"); REQUIRE(o.outDir == std::filesystem::path("o"));
}
TEST_CASE("CLI rejects bad values", "[app]") {
    /* "--teams t.csv --model elo" and "--teams t.csv --runs 0" and missing --teams -> REQUIRE_THROWS_AS(..., CLI::ParseError) */
}
```

- [ ] **Step 2: Testy end-to-end `runApp` (prawdziwe dane z `data/`)**

```cpp
TEST_CASE("Same seed gives identical console output", "[app][integration]") {
    /* runApp twice with runs 2000, seed 1 -> return 0, identical `out` strings, output contains "ESP" */
}
TEST_CASE("Full real results make Spain champion with certainty", "[app][integration]") {
    /* --results data/results_euro2024.csv, runs 500 -> output line for ESP shows 100.0 in WIN column */
}
TEST_CASE("Timeline with all results writes seven checkpoints", "[app][integration]") {
    /* --results … --timeline --out tmp -> timeline.csv has 1 + 7*24 lines */
}
TEST_CASE("Missing teams file exits with code 2", "[app]") {
    /* teamsPath = "nope.csv" -> returns 2, err contains "nope.csv" and "cannot open" */
}
TEST_CASE("Single tournament mode prints the final", "[app][integration]") { /* --single --seed 3 -> contains "M51" */ }
```

- [ ] **Step 3: Run — Expected: FAIL (brak `app/`)**
- [ ] **Step 4: Zaimplementuj `configureCli`, `runApp`, `main`**
- [ ] **Step 5: Run: `cmake --build --preset debug && ctest --preset debug -R "\[app\]"` — Expected: PASS**
- [ ] **Step 6: Ręczna weryfikacja wydajności (NFR-03)** — Run: `cmake --preset release && cmake --build --preset release`, potem `build/release/app/eurosim --teams data/teams_euro2024.csv --runs 100000 --threads 8 --seed 1` (na Windows: `build/release/app/Release/eurosim.exe`). Expected: wynik w < 10 s; czas wpisz do opisu PR.
- [ ] **Step 7: Commit** — `git commit -m "feat(app): add eurosim command-line program"`

---

### Task C7 (COULD): Raport JSON i analizy ścieżki w plikach

**Files:**
- Modify: `cmake/Dependencies.cmake` (nlohmann/json `v3.11.3`), `app/app.cpp` (zapis `report.json` przy `--out`)
- Create: `src/report/include/eurosim/report/json_report.hpp`, `src/report/json_report.cpp`
- Test: `tests/report/json_report_test.cpp`

**Interfaces:**
- Produces:

```cpp
namespace eurosim::report {
struct ReportMetadata { std::uint64_t seed; std::int64_t runs; int threads; std::string model; bool dynamicElo; std::string version; };
void writeJsonReport(const std::filesystem::path& file, const montecarlo::Stats& stats,
                     std::span<const core::Team> teams, const ReportMetadata& metadata);
}
```

Schemat: `{"metadata": {...}, "teams": [{"code", "name", "group", "elo", "stages": {"r16","qf","sf","final","champion"}, "groupPositions": [p1,p2,p3,p4], "advancedAsThird"}], "finals": [{"teamA","teamB","probability"}], "roundOf16Opponents": {"<code>": [{"opponent","probability"}]}}`.

- [ ] **Step 1: Test** — zapis, odczyt `nlohmann::json::parse`, `teams.size() == 24`, suma `stages.champion` ≈ 1 (±1e-9), `metadata.seed` zgodne.
- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "json"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(report): add JSON report"`

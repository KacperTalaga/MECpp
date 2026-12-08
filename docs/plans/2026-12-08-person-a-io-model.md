# Osoba A — dane (`io/`) i model meczu (`model/`) — plan implementacji

> **Dla agentów:** jeśli masz skill `superpowers:subagent-driven-development` (zalecany) lub `superpowers:executing-plans`, użyj go do realizacji planu zadanie po zadaniu. W przeciwnym razie wykonuj zadania po kolei. Kroki mają checkboxy (`- [ ]`). Przed startem przeczytaj [AGENTS.md](../../AGENTS.md). **Warunek startu: M0 zmergowany do `main`.**

**Cel:** wczytywanie drużyn, wyników i konfiguracji z plików oraz skalibrowane modele meczu (Poisson, kwadransowy), rzuty karne i dynamiczne ELO — wszystko za interfejsami z `core/`.

**Architektura:** `eurosim_io` zależy tylko od `eurosim_core`; parsery przyjmują `std::istream` (testowalne bez plików), cienkie funkcje `read…(path)` otwierają plik. `eurosim_model` zależy tylko od `eurosim_core`; implementuje `IMatchSimulator` i `IRatingUpdater`. Konfiguracja przechodzi jako `std::map<std::string, std::string>`, więc `io` nie zależy od `model`.

**Stack:** C++20, Catch2 v3, `core::Rng`.

**Spec:** [docs/2026-12-08-euro-sim-design.md](../2026-12-08-euro-sim-design.md) — sekcje 6.1, 6.2, 6.3. Diagramy: [architecture.md §4](../analysis/architecture.md), [flows.md §4–5](../analysis/flows.md).

## Global Constraints

- Wszystko z [M0 — Global Constraints](2026-12-08-m0-foundation.md#global-constraints).
- Niezmiennik `TeamId`: `teams[i].id == i` oraz `i == groupIndex(group) * 4 + (groupPosition - 1)` — `parseTeams` sortuje po (grupa, pozycja) i nadaje `id`.
- Wartości domyślne parametrów (spec 6.2–6.3, kalibracja policzona analitycznie, max. błąd ≈ 0.01): `mu = 1.3`, `beta = 0.88` (Poisson), `quarterBeta = 0.92` (kwadransowy), `hostBonus = 100`, `eloK = 50`, `penaltyBaseRate = 0.75`, `penaltySkillWeight = 0.05`, `dynamicElo = true`.
- Kryterium kalibracji (spec 6.2): dla `d ∈ {0, 100, 200, 300, 400}` `|P(wygr. A) + 0.5·P(remis) − W_e(d)| < 0.03`, `W_e(d) = 1 / (10^(−d/400) + 1)`.
- Komunikaty `InputError`: nazwa pliku + numer linii (1 = nagłówek).
- Agent nie wymyśla danych ELO — Task A9 wypełnia człowiek z eloratings.net.

## Review Focus

1. **CSV z CRLF i BOM UTF-8** (Excel/Notatnik) — wczytuje się identycznie jak z LF. Test w A1.
2. **Pusta linia na końcu pliku / linie z samymi spacjami** — ignorowane, nie błąd „za mało kolumn”. Test w A1.
3. **Mecz pucharowy w pliku wyników zremisowany bez karnych albo z remisem w karnych** — `InputError` z numerem linii. Test w A2.
4. **Skrajna różnica ELO (np. 2100 vs 1300, d = 800)** — model zwraca poprawny wynik, λ mieści się w limicie `Rng::poisson` (≤ 30), karne się kończą. Test w A6.
5. **`volatility = 0`** — `initialState` daje `formOffset == 0.0` dokładnie (bez `NaN`). Test w A7.

---

## Struktura plików

```
src/io/CMakeLists.txt
src/io/include/eurosim/io/teams_reader.hpp     # parseTeams, readTeams, indexByCode
src/io/include/eurosim/io/results_reader.hpp   # parseResults, readResults
src/io/include/eurosim/io/config_reader.hpp    # ConfigValues, parseConfig, readConfig
src/io/csv.hpp, src/io/csv.cpp                 # prywatne: splitCsvLine, trim, stripBom, parseInt/Double
src/io/teams_reader.cpp, results_reader.cpp, config_reader.cpp
src/model/CMakeLists.txt
src/model/include/eurosim/model/model_params.hpp
src/model/include/eurosim/model/strength.hpp
src/model/include/eurosim/model/penalty_shootout_model.hpp
src/model/include/eurosim/model/poisson_match_model.hpp
src/model/include/eurosim/model/quarter_hour_match_model.hpp
src/model/include/eurosim/model/elo_rating_updater.hpp
src/model/*.cpp (po jednym na nagłówek)
tests/io/*_test.cpp, tests/io/data/teams_crlf_bom.csv
tests/model/*_test.cpp
data/teams_euro2024.csv, data/model.ini, data/README.md
```

---

### Task A1: Wczytywanie drużyn

**Files:**
- Create: `src/io/CMakeLists.txt`, `src/io/csv.hpp`, `src/io/csv.cpp`, `src/io/include/eurosim/io/teams_reader.hpp`, `src/io/teams_reader.cpp`
- Test: `tests/io/CMakeLists.txt`, `tests/io/teams_reader_test.cpp`, `tests/io/data/teams_crlf_bom.csv`

**Interfaces:**
- Consumes: `core::Team`, `core::TeamId`, `core::InputError`, `core::groupIndex` (M0).
- Produces:

```cpp
namespace eurosim::io {
[[nodiscard]] std::vector<core::Team> parseTeams(std::istream& in, const std::string& sourceName);
[[nodiscard]] std::vector<core::Team> readTeams(const std::filesystem::path& path);   // InputError(path, 0, "cannot open file")
[[nodiscard]] std::map<std::string, core::TeamId> indexByCode(const std::vector<core::Team>& teams);
}
```

Format (nagłówek dokładnie): `code,name,group,position,elo,host,volatility,penalty_skill`. Walidacja (każdy błąd → `InputError(sourceName, numerLinii, opis)`): zły nagłówek; liczba kolumn ≠ 8; `group` spoza A–F; `position` spoza 1–4; `elo`, `volatility`, `penalty_skill` nieliczbowe; `host` ≠ 0/1; `volatility < 0`; `penalty_skill` spoza [−1, 1]; powtórzony `code`; powtórzona para (group, position) — linia drugiego wystąpienia. Po wczytaniu: liczba drużyn ≠ 24 → `InputError(sourceName, 0, "expected 24 teams, got N")`. Wynik posortowany po (grupa, pozycja), `id` nadane według niezmiennika.

- [ ] **Step 1: Testy**

Helper w teście: `std::string validTeamsCsv()` buduje poprawny plik z 24 wierszami (kody jak w `makeTestTeams()`, ELO dowolne), wiersze celowo **nie** w kolejności grup.

```cpp
TEST_CASE("Valid teams file is parsed and ordered by group and position", "[io]") {
    std::istringstream in(validTeamsCsv());
    auto teams = io::parseTeams(in, "teams.csv");
    REQUIRE(teams.size() == 24);
    for (std::size_t i = 0; i < 24; ++i) REQUIRE(teams[i].id == i);
    REQUIRE(teams[0].code == "GER"); REQUIRE(teams[0].isHost);
    REQUIRE(teams[23].code == "CZE");
}
TEST_CASE("Index by code maps every code to its id", "[io]") {
    std::istringstream in(validTeamsCsv());
    auto index = io::indexByCode(io::parseTeams(in, "teams.csv"));
    REQUIRE(index.at("POL") == 12);
}
TEST_CASE("CRLF line endings and UTF-8 BOM are accepted", "[io]") {
    auto teams = io::readTeams(EUROSIM_TEST_DATA_DIR "/teams_crlf_bom.csv");   // definicja z CMake
    REQUIRE(teams.size() == 24);
    REQUIRE(teams[0].code == "GER");
}
TEST_CASE("Trailing blank lines are ignored", "[io]") {
    std::istringstream in(validTeamsCsv() + "\n\n   \n");
    REQUIRE(io::parseTeams(in, "teams.csv").size() == 24);
}
TEST_CASE("Invalid team rows report file and line", "[io]") {
    // Each case replaces line 5 of the valid file.
    auto [row, fragment] = GENERATE(table<std::string, std::string>({
        {"POL,Poland,X,1,1800,0,40,0", "group"},
        {"POL,Poland,D,5,1800,0,40,0", "position"},
        {"POL,Poland,D,1,abc,0,40,0", "elo"},
        {"POL,Poland,D,1,1800,2,40,0", "host"},
        {"POL,Poland,D,1,1800,0,-1,0", "volatility"},
        {"POL,Poland,D,1,1800,0,40,1.5", "penalty_skill"},
        {"POL,Poland,D,1,1800,0,40", "columns"}}));
    std::istringstream in(replaceLine(validTeamsCsv(), 5, row));
    REQUIRE_THROWS_WITH(io::parseTeams(in, "teams.csv"),
                        Catch::Matchers::StartsWith("teams.csv:5:") && Catch::Matchers::ContainsSubstring(fragment));
}
TEST_CASE("Duplicate code and wrong team count are rejected", "[io]") {
    std::istringstream dup(replaceLine(validTeamsCsv(), 3, duplicateOfLine2()));
    REQUIRE_THROWS_WITH(io::parseTeams(dup, "teams.csv"), Catch::Matchers::ContainsSubstring("duplicate"));
    std::istringstream few(firstLines(validTeamsCsv(), 10));
    REQUIRE_THROWS_WITH(io::parseTeams(few, "teams.csv"), Catch::Matchers::ContainsSubstring("expected 24 teams"));
}
```

`tests/io/data/teams_crlf_bom.csv` — ten sam poprawny plik zapisany z BOM (`EF BB BF`) i CRLF (`.gitattributes` z M0 chroni go przed konwersją).

- [ ] **Step 2: Run: `cmake --build --preset debug` — Expected: FAIL (brak `teams_reader.hpp`)**
- [ ] **Step 3: Zaimplementuj `csv.hpp/.cpp` (podział po przecinku bez cudzysłowów — nazwy drużyn bez przecinków; `trim` usuwa spacje i `\r`; `stripBom` dla pierwszej linii; liczby przez `std::from_chars`) oraz `parseTeams`, `readTeams`, `indexByCode`**
- [ ] **Step 4: Run: `cmake --build --preset debug && ctest --preset debug -R "teams|Index|CRLF|blank|Invalid team|Duplicate"` — Expected: PASS**
- [ ] **Step 5: Commit**

```bash
git add src/io tests/io
git commit -m "feat(io): parse and validate teams CSV"
```

---

### Task A2: Wczytywanie wyników ustalonych (scenariusze)

**Files:**
- Create: `src/io/include/eurosim/io/results_reader.hpp`, `src/io/results_reader.cpp`
- Test: `tests/io/results_reader_test.cpp`

**Interfaces:**
- Consumes: A1 (`csv.hpp`), `core::FixedResults`, `core::stageOfMatch`.
- Produces:

```cpp
namespace eurosim::io {
[[nodiscard]] core::FixedResults parseResults(std::istream& in, const std::string& sourceName,
                                              const std::map<std::string, core::TeamId>& index);
[[nodiscard]] core::FixedResults readResults(const std::filesystem::path& path,
                                             const std::map<std::string, core::TeamId>& index);
}
```

Nagłówek: `match,teamA,teamB,goalsA,goalsB,extra_time,pen_a,pen_b`. `stage` = `core::stageOfMatch(match)`. Walidacja (→ `InputError` z linią): `match` spoza 1–51; powtórzony `match`; nieznany kod; `teamA == teamB`; gole < 0 lub nieliczbowe; `extra_time` ≠ 0/1; dokładnie jedno z `pen_a`/`pen_b` puste; mecz grupowy z `extra_time = 1` lub karnymi; mecz pucharowy zremisowany bez `extra_time = 1` i karnych; karne z remisem (`pen_a == pen_b`); karne przy niezremisowanym meczu. **Nie** sprawdza, czy para drużyn pasuje do terminarza — to robi `ITournament::validate` (Osoba B).

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Group and knockout results are parsed", "[io]") {
    std::istringstream in(
        "match,teamA,teamB,goalsA,goalsB,extra_time,pen_a,pen_b\n"
        "1,GER,SCO,5,1,0,,\n"
        "45,ESP,GER,2,1,1,,\n"
        "46,POR,FRA,0,0,1,3,5\n");
    auto fixed = io::parseResults(in, "r.csv", testIndex());
    REQUIRE(fixed.byMatchNumber.size() == 3);
    REQUIRE(fixed.byMatchNumber.at(1).stage == core::Stage::Group);
    REQUIRE(fixed.byMatchNumber.at(45).extraTime);
    REQUIRE(fixed.byMatchNumber.at(46).winner() == testIndex().at("FRA"));
}
TEST_CASE("Invalid result rows report file and line", "[io]") {
    auto [row, fragment] = GENERATE(table<std::string, std::string>({
        {"52,GER,SCO,1,0,0,,", "match"},
        {"1,GER,XXX,1,0,0,,", "unknown team"},
        {"1,GER,GER,1,0,0,,", "same team"},
        {"1,GER,SCO,-1,0,0,,", "goals"},
        {"1,GER,SCO,1,1,1,,", "group"},
        {"37,GER,DEN,1,1,0,,", "draw"},
        {"37,GER,DEN,1,1,1,4,4", "penalties"},
        {"37,GER,DEN,2,1,1,4,3", "penalties"},
        {"37,GER,DEN,1,1,1,4,", "penalties"}}));
    std::istringstream in("match,teamA,teamB,goalsA,goalsB,extra_time,pen_a,pen_b\n" + row + "\n");
    REQUIRE_THROWS_WITH(io::parseResults(in, "r.csv", testIndex()),
                        Catch::Matchers::StartsWith("r.csv:2:") && Catch::Matchers::ContainsSubstring(fragment));
}
TEST_CASE("Duplicate match number is rejected", "[io]") {
    std::istringstream in("match,teamA,teamB,goalsA,goalsB,extra_time,pen_a,pen_b\n1,GER,SCO,1,0,0,,\n1,GER,SCO,2,0,0,,\n");
    REQUIRE_THROWS_WITH(io::parseResults(in, "r.csv", testIndex()), Catch::Matchers::StartsWith("r.csv:3:"));
}
```

`testIndex()` = `io::indexByCode(testing::makeTestTeams())` (link `eurosim_test_support`).

- [ ] **Step 2: Run — Expected: FAIL (brak `results_reader.hpp`)**
- [ ] **Step 3: Zaimplementuj `parseResults`, `readResults`**
- [ ] **Step 4: Run: `ctest --preset debug -R "results|result rows|Duplicate match"` — Expected: PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(io): parse and validate fixed results CSV"`

---

### Task A3: Konfiguracja `key = value` i `ModelParams`

**Files:**
- Create: `src/io/include/eurosim/io/config_reader.hpp`, `src/io/config_reader.cpp`, `src/model/CMakeLists.txt`, `src/model/include/eurosim/model/model_params.hpp`, `src/model/model_params.cpp`
- Test: `tests/io/config_reader_test.cpp`, `tests/model/CMakeLists.txt`, `tests/model/model_params_test.cpp`

**Interfaces:**
- Produces:

```cpp
namespace eurosim::io {
using ConfigValues = std::map<std::string, std::string>;
[[nodiscard]] ConfigValues parseConfig(std::istream& in, const std::string& sourceName);
[[nodiscard]] ConfigValues readConfig(const std::filesystem::path& path);
}
namespace eurosim::model {
struct ModelParams {
    double mu = 1.3;  double beta = 0.88;  double quarterBeta = 0.92;  double hostBonus = 100.0;
    double eloK = 50.0;  double penaltyBaseRate = 0.75;  double penaltySkillWeight = 0.05;  bool dynamicElo = true;
    /// Keys: mu, beta, quarter_beta, host_bonus, elo_k, penalty_base_rate, penalty_skill_weight, dynamic_elo (0/1).
    /// Missing keys keep defaults; unknown key or bad value -> InputError("config", 0, ...).
    [[nodiscard]] static ModelParams fromConfig(const std::map<std::string, std::string>& values);
};
}
```

`parseConfig`: linie `klucz = wartość` (spacje obcinane), `#` zaczyna komentarz, puste linie ignorowane; brak `=` lub powtórzony klucz → `InputError` z linią.

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Config lines, comments and blanks are parsed", "[io]") {
    std::istringstream in("# model\nmu = 1.4\n\nbeta=0.9  # tuned\n");
    auto v = io::parseConfig(in, "model.ini");
    REQUIRE(v.at("mu") == "1.4"); REQUIRE(v.at("beta") == "0.9"); REQUIRE(v.size() == 2);
}
TEST_CASE("Config line without '=' is rejected", "[io]") {
    std::istringstream in("mu 1.4\n");
    REQUIRE_THROWS_WITH(io::parseConfig(in, "model.ini"), Catch::Matchers::StartsWith("model.ini:1:"));
}
TEST_CASE("ModelParams defaults match the spec", "[model]") {
    model::ModelParams p;
    REQUIRE(p.mu == 1.3); REQUIRE(p.beta == 0.88); REQUIRE(p.quarterBeta == 0.92);
    REQUIRE(p.hostBonus == 100.0); REQUIRE(p.eloK == 50.0); REQUIRE(p.dynamicElo);
}
TEST_CASE("ModelParams overrides known keys and rejects unknown ones", "[model]") {
    auto p = model::ModelParams::fromConfig({{"mu", "1.5"}, {"dynamic_elo", "0"}});
    REQUIRE(p.mu == 1.5); REQUIRE_FALSE(p.dynamicElo); REQUIRE(p.beta == 0.88);
    REQUIRE_THROWS_AS(model::ModelParams::fromConfig({{"muu", "1"}}), core::InputError);
    REQUIRE_THROWS_AS(model::ModelParams::fromConfig({{"mu", "abc"}}), core::InputError);
}
```

- [ ] **Step 2: Run — Expected: FAIL**
- [ ] **Step 3: Zaimplementuj**
- [ ] **Step 4: Run: `ctest --preset debug -R "Config|ModelParams"` — Expected: PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(model): add model parameters loaded from key-value config"`

---

### Task A4: Siła efektywna i oczekiwane gole

**Files:**
- Create: `src/model/include/eurosim/model/strength.hpp`, `src/model/strength.cpp`
- Test: `tests/model/strength_test.cpp`

**Interfaces:**
- Produces:

```cpp
namespace eurosim::model {
/// currentElo + formOffset + (isHost ? hostBonus : 0)
[[nodiscard]] double effectiveElo(const core::Team& team, const core::TeamState& state, const ModelParams& params);
struct ExpectedGoals { double a; double b; };
/// a = mu * exp(beta * d / 400), b = mu * exp(-beta * d / 400), d = eloDiff (A minus B)
[[nodiscard]] ExpectedGoals expectedGoals(double eloDiff, double mu, double beta);
}
```

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Effective Elo adds form and host bonus", "[model]") {
    core::Team host{.id = 0, .code = "GER", .isHost = true}, away{.id = 1, .code = "SCO"};
    model::ModelParams p;
    REQUIRE(model::effectiveElo(host, {1900.0, -15.0}, p) == 1985.0);
    REQUIRE(model::effectiveElo(away, {1800.0, 20.0}, p) == 1820.0);
}
TEST_CASE("Expected goals are symmetric and grow with Elo difference", "[model]") {
    auto even = model::expectedGoals(0.0, 1.3, 0.88);
    REQUIRE(even.a == 1.3); REQUIRE(even.b == 1.3);
    auto fav = model::expectedGoals(400.0, 1.3, 0.88);
    REQUIRE_THAT(fav.a, Catch::Matchers::WithinRel(1.3 * std::exp(0.88), 1e-12));
    REQUIRE_THAT(fav.a * fav.b, Catch::Matchers::WithinRel(1.3 * 1.3, 1e-12));
}
```

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "Effective|Expected goals"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(model): add effective strength and expected goals"`

---

### Task A5: Rzuty karne

**Files:**
- Create: `src/model/include/eurosim/model/penalty_shootout_model.hpp`, `src/model/penalty_shootout_model.cpp`
- Test: `tests/model/penalty_shootout_model_test.cpp`

**Interfaces:**
- Produces:

```cpp
namespace eurosim::model {
class PenaltyShootoutModel {
public:
    explicit PenaltyShootoutModel(ModelParams params);
    /// clamp(penaltyBaseRate + w * shooterSkill - w * keeperTeamSkill, 0.5, 0.95), w = penaltySkillWeight
    [[nodiscard]] double conversionProbability(double shooterSkill, double keeperTeamSkill) const;
    /// 5 rounds (A kicks first), stops early when one side cannot catch up; then sudden-death rounds.
    [[nodiscard]] core::PenaltyShootout shoot(const core::Team& a, const core::Team& b, core::Rng& rng) const;
};
}
```

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Conversion probability is clamped", "[model][penalties]") {
    model::PenaltyShootoutModel m{model::ModelParams{}};
    REQUIRE(m.conversionProbability(0.0, 0.0) == 0.75);
    REQUIRE_THAT(m.conversionProbability(1.0, -1.0), Catch::Matchers::WithinAbs(0.85, 1e-12));
    model::ModelParams wide; wide.penaltySkillWeight = 1.0;
    model::PenaltyShootoutModel w{wide};
    REQUIRE(w.conversionProbability(1.0, -1.0) == 0.95);
    REQUIRE(w.conversionProbability(-1.0, 1.0) == 0.5);
}
TEST_CASE("Shoot-out always has a winner and plausible score", "[model][penalties]") {
    model::PenaltyShootoutModel m{model::ModelParams{}}; core::Rng rng(21);
    core::Team a{.id = 0}, b{.id = 1};
    for (int i = 0; i < 100000; ++i) {
        auto s = m.shoot(a, b, rng);
        REQUIRE(s.goalsA != s.goalsB);
        REQUIRE(std::abs(s.goalsA - s.goalsB) <= 3);   // early stop: a 5-round lead never exceeds 3
    }
}
TEST_CASE("Equal teams win shoot-outs about half the time", "[model][penalties]") {
    model::PenaltyShootoutModel m{model::ModelParams{}}; core::Rng rng(22);
    core::Team a{.id = 0}, b{.id = 1}; int winsA = 0; const int n = 100000;
    for (int i = 0; i < n; ++i) { auto s = m.shoot(a, b, rng); winsA += s.goalsA > s.goalsB; }
    REQUIRE_THAT(winsA / double(n), Catch::Matchers::WithinAbs(0.5, 0.01));
}
```

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "Conversion|Shoot-out|shoot-outs"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(model): add penalty shoot-out model"`

---

### Task A6: Model Poissona (z dogrywką) + kalibracja

**Files:**
- Create: `src/model/include/eurosim/model/poisson_match_model.hpp`, `src/model/poisson_match_model.cpp`
- Test: `tests/model/poisson_match_model_test.cpp`, `tests/model/calibration.hpp` (helper współdzielony z A8)

**Interfaces:**
- Consumes: A3–A5, `core::IMatchSimulator`.
- Produces:

```cpp
namespace eurosim::model {
class PoissonMatchModel final : public core::IMatchSimulator {
public:
    explicit PoissonMatchModel(ModelParams params);
    [[nodiscard]] core::MatchResult play(const core::MatchContext& context, int matchNumber,
                                         core::Rng& rng) const override;
};
}
// tests/model/calibration.hpp
/// Plays n group-stage matches between two teams whose effective Elo differs by `d`; returns P(win A) + 0.5 P(draw).
double expectedScore(const core::IMatchSimulator& sim, double d, int n, core::Rng& rng);
```

Algorytm: λ z `expectedGoals(effectiveElo(a) − effectiveElo(b), mu, beta)`; gole ~ `rng.poisson(λ)` (najpierw A, potem B — kolejność losowań ustalona dla determinizmu). Gdy `context.knockout` i remis: dogrywka `poisson(λ/3)` dla A, potem B, `extraTime = true`, gole dodane do wyniku; nadal remis → `PenaltyShootoutModel::shoot`. `stage = context.stage`, `matchNumber` z parametru, `teamA = context.a.id`.

- [ ] **Step 1: Testy**

```cpp
TEST_CASE("Poisson model is calibrated against the Elo expectation", "[model][calibration]") {
    model::PoissonMatchModel sim{model::ModelParams{}}; core::Rng rng(100);
    for (double d : {0.0, 100.0, 200.0, 300.0, 400.0}) {
        double we = 1.0 / (std::pow(10.0, -d / 400.0) + 1.0);
        REQUIRE_THAT(expectedScore(sim, d, 100000, rng), Catch::Matchers::WithinAbs(we, 0.03));
    }
}
TEST_CASE("Equal teams score about mu goals each", "[model]") { /* mean goalsA and goalsB over 100000 within 0.02 of 1.3 */ }
TEST_CASE("Group matches can end goalless and never go to extra time", "[model]") {
    /* 10000 group matches at d = 0: at least one 0-0; no result has extraTime or penalties */
}
TEST_CASE("Knockout matches always produce a winner", "[model]") {
    /* 10000 knockout matches at d = 0: winner() never asserts; extraTime set iff 90-minute draw happened
       (check: penalties implies extraTime and goalsA == goalsB) */
}
TEST_CASE("Extreme Elo gap still yields valid results", "[model]") {
    /* d = 800 (2100 vs 1300), 10000 knockout matches: completes, favourite wins > 95% */
}
```

- [ ] **Step 2: Run — Expected: FAIL (brak `poisson_match_model.hpp`)**
- [ ] **Step 3: Zaimplementuj `PoissonMatchModel` i helper `expectedScore`**
- [ ] **Step 4: Run: `ctest --preset debug -R "Poisson|mu goals|goalless|Knockout matches|Extreme"` — Expected: PASS; kalibracja dla domyślnego β = 0.88 daje błąd ≈ 0.01**
- [ ] **Step 5: Commit** — `git commit -m "feat(model): add calibrated Poisson match model with extra time"`

---

### Task A7: Dynamiczne ELO i forma (`EloRatingUpdater`)

**Files:**
- Create: `src/model/include/eurosim/model/elo_rating_updater.hpp`, `src/model/elo_rating_updater.cpp`
- Test: `tests/model/elo_rating_updater_test.cpp`

**Interfaces:**
- Produces:

```cpp
namespace eurosim::model {
class EloRatingUpdater final : public core::IRatingUpdater {
public:
    explicit EloRatingUpdater(ModelParams params);
    /// {team.elo, rng.normal(0, team.volatility)}
    [[nodiscard]] core::TeamState initialState(const core::Team& team, core::Rng& rng) const override;
    /// No-op when !params.dynamicElo. Otherwise ΔR = eloK * G * (W - W_e); A += ΔR, B -= ΔR.
    /// W_e uses currentElo + host bonus (NOT form). Shoot-out counts as draw (W = 0.5).
    void update(const core::MatchResult& result, const core::Team& a, const core::Team& b,
                core::TeamState& stateA, core::TeamState& stateB) const override;
    [[nodiscard]] static double expectedResult(double eloDiff);   // 1 / (10^(-d/400) + 1)
    [[nodiscard]] static double goalMultiplier(int goalDiff);     // |n|<=1:1, 2:1.5, 3:1.75, n>=4: 1.75+(n-3)/8
};
}
```

- [ ] **Step 1: Testy (wartości policzone ręcznie, K = 50)**

```cpp
TEST_CASE("Goal multiplier follows World Football Elo", "[model][elo]") {
    using U = model::EloRatingUpdater;
    REQUIRE(U::goalMultiplier(0) == 1.0); REQUIRE(U::goalMultiplier(1) == 1.0);
    REQUIRE(U::goalMultiplier(2) == 1.5); REQUIRE(U::goalMultiplier(-3) == 1.75);
    REQUIRE(U::goalMultiplier(4) == 1.875); REQUIRE(U::goalMultiplier(5) == 2.0);
}
TEST_CASE("Elo updates match hand-computed values", "[model][elo]") {
    model::EloRatingUpdater u{model::ModelParams{}};
    core::Team a{.id = 0}, b{.id = 1}, host{.id = 2, .isHost = true};
    auto upd = [&](const core::Team& ta, double ea, int ga, int gb, std::optional<core::PenaltyShootout> pens = {}) {
        core::TeamState sa{ea, 999.0}, sb{1800.0, -999.0};   // form must be ignored
        core::MatchResult r{.matchNumber = 37, .stage = core::Stage::RoundOf16, .teamA = ta.id, .teamB = b.id,
                            .goalsA = ga, .goalsB = gb, .extraTime = pens.has_value(), .penalties = pens};
        u.update(r, ta, b, sa, sb);
        return std::pair{sa.currentElo, sb.currentElo};
    };
    REQUIRE_THAT(upd(a, 1800, 2, 0).first, Catch::Matchers::WithinAbs(1837.5, 1e-9));          // d=0, G=1.5
    REQUIRE_THAT(upd(a, 1900, 1, 0).first, Catch::Matchers::WithinAbs(1917.99675, 1e-4));      // d=100
    REQUIRE_THAT(upd(host, 1800, 1, 1).first, Catch::Matchers::WithinAbs(1792.99675, 1e-4));   // host: d=100, draw
    REQUIRE_THAT(upd(a, 1800, 4, 0).second, Catch::Matchers::WithinAbs(1753.125, 1e-9));       // G=1.875
    REQUIRE(upd(a, 1800, 1, 1, core::PenaltyShootout{5, 4}).first == 1800.0);                  // shoot-out = draw
}
TEST_CASE("Static Elo leaves ratings untouched", "[model][elo]") { /* dynamicElo=false: update changes nothing */ }
TEST_CASE("Initial state draws form from team volatility", "[model][elo]") {
    /* volatility 0 -> formOffset == 0.0 exactly; volatility 40 -> 100000 draws: mean ≈ 0 (±0.5), sd ≈ 40 (±1%) */
}
```

- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "\[elo\]|Goal multiplier|Elo updates|Static Elo|Initial state"` PASS**
- [ ] **Step 5: Commit** — `git commit -m "feat(model): add dynamic Elo updater and team form"`

---

### Task A8: Model kwadransowy + kalibracja (SHOULD)

**Files:**
- Create: `src/model/include/eurosim/model/quarter_hour_match_model.hpp`, `src/model/quarter_hour_match_model.cpp`
- Test: `tests/model/quarter_hour_match_model_test.cpp`

**Interfaces:**
- Produces: `class QuarterHourMatchModel final : public core::IMatchSimulator` z konstruktorem `explicit QuarterHourMatchModel(ModelParams)` i `play(...)` jak w A6.

Algorytm: λ z `expectedGoals(d, mu, quarterBeta)`; `p = 1 − exp(−λ/6)` na kwadrans; 6 kwadransów, w każdym najpierw `bernoulli(pA)`, potem `bernoulli(pB)`; dogrywka (tylko KO przy remisie): 2 kolejne kwadranse z tym samym `p`; potem karne.

- [ ] **Step 1: Testy** — te same przypadki co w A6 (kalibracja z `quarterBeta`, gol nigdy > 6 w 90 min dla drużyny: `REQUIRE(r.goalsA <= 6)` dla meczów grupowych, KO ma zwycięzcę, d = 800 kończy się poprawnie).
- [ ] **Step 2–4: Run FAIL → implementacja → `ctest --preset debug -R "Quarter"` PASS (błąd kalibracji ≈ 0.01 dla 0.92)**
- [ ] **Step 5: Commit** — `git commit -m "feat(model): add quarter-hour match model"`

---

### Task A9: Dane Euro 2024 i dokumentacja parametrów (człowiek + agent)

**Files:**
- Create: `data/teams_euro2024.csv`, `data/model.ini`, `data/README.md`
- Test: `tests/io/data_files_test.cpp`

- [ ] **Step 1 (człowiek):** Wpisz ELO 24 drużyn z World Football Elo Ratings (eloratings.net) **w stanie z 13.06.2024**. Gospodarz: GER (`host = 1`). `volatility = 40`, `penalty_skill = 0` dla wszystkich, chyba że zespół ustali inaczej z uzasadnieniem w `data/README.md`.
- [ ] **Step 2:** `data/model.ini` z wartościami domyślnymi z Global Constraints (klucze jak w A3) i komentarzem o kalibracji.
- [ ] **Step 3:** `data/README.md`: źródło i data ELO, link, opis kolumn, uzasadnienie `volatility`/`penalty_skill`.
- [ ] **Step 4: Test plików z repo**

```cpp
TEST_CASE("Repository data files load", "[io][data]") {
    auto teams = io::readTeams(EUROSIM_DATA_DIR "/teams_euro2024.csv");
    REQUIRE(teams.size() == 24);
    REQUIRE(teams[0].code == "GER"); REQUIRE(teams[0].isHost);
    auto params = model::ModelParams::fromConfig(io::readConfig(EUROSIM_DATA_DIR "/model.ini"));
    REQUIRE(params.beta == 0.88);
}
```

- [ ] **Step 5: Run: `ctest --preset debug -R "Repository data"` — Expected: PASS**
- [ ] **Step 6: Commit** — `git commit -m "feat(data): add Euro 2024 team ratings and model config"`

---

## Integracja (M2) — co Osoba A dostarcza innym

| Dla kogo | Co | Skąd |
|---|---|---|
| Osoba B | `PoissonMatchModel`, `EloRatingUpdater` (do testu integracyjnego), `readTeams`, `readResults` | A1, A2, A6, A7 |
| Osoba C | wszystko powyżej + `readConfig`, `ModelParams::fromConfig`, `QuarterHourMatchModel` (`--model quarter`) | A3, A8 |

# AGENTS.md — zasady dla agentów AI i ludzi pracujących nad EuroSim

Ten plik obowiązuje **każdego agenta AI** (Claude Code, Codex, Copilot, Cursor, …) i każdą osobę z zespołu.
Celem jest to, żeby kod napisany przez trzy różne osoby (i ich agentów) wyglądał, jakby napisała go jedna osoba.

> Jeśli coś w tym pliku koliduje z poleceniem osoby, z którą pracujesz — zapytaj ją, zanim złamiesz zasadę.
> Jeśli coś koliduje z dokumentem projektowym — dokument projektowy wygrywa, a ten plik trzeba poprawić.

---

## 0. Zanim napiszesz pierwszą linijkę

1. Przeczytaj **dokument projektowy**: [`docs/2026-12-08-euro-sim-design.md`](docs/2026-12-08-euro-sim-design.md).
2. Przeczytaj **dokumentację analityczną** w [`docs/analysis/`](docs/analysis/README.md) — szczególnie diagram modułów i diagram klas.
3. Otwórz **swój plan implementacji** w [`docs/plans/`](docs/plans/README.md) i ustal, które zadanie (np. „B2”) realizujesz. Plan podaje dokładne sygnatury, testy i komendy — trzymaj się ich.
4. Ustal, **w którym module** pracujesz i **kto jest jego właścicielem** (sekcja 2). Nie wychodź poza ten moduł bez zgody.
5. Sprawdź, czy zadanie nie wymaga zmiany w `src/core/`. Jeśli tak — **zatrzymaj się i zapytaj** (sekcja 2.2).

---

## 1. Projekt w skrócie

EuroSim to konsolowy program w C++20 symulujący mistrzostwa Europy w formacie Euro 2024
(24 drużyny, 6 grup, 1/8 → finał) i powtarzający turniej metodą Monte Carlo (domyślnie 100 000 razy).
Wyróżniki: scenariusze „co jeśli” (część wyników ustalona), oś czasu szans, dynamiczne ELO, przewaga gospodarza,
deterministyczne wyniki niezależne od liczby wątków i platformy.

---

## 2. Moduły i właściciele

| Moduł | Katalog | Target CMake | Właściciel | Namespace |
|---|---|---|---|---|
| Typy wspólne, interfejsy, `Rng` | `src/core/` | `eurosim_core` | **wszyscy** (zmiana = zgoda całej trójki) | `eurosim::core` |
| Wczytywanie danych | `src/io/` | `eurosim_io` | Osoba A | `eurosim::io` |
| Modele meczu, karne, ELO | `src/model/` | `eurosim_model` | Osoba A | `eurosim::model` |
| Regulamin, grupy, drabinka | `src/tournament/` | `eurosim_tournament` | Osoba B | `eurosim::tournament` |
| Monte Carlo, statystyki, scenariusze | `src/montecarlo/` | `eurosim_montecarlo` | Osoba C | `eurosim::montecarlo` |
| Raporty (konsola/CSV/JSON) | `src/report/` | `eurosim_report` | Osoba C | `eurosim::report` |
| CLI | `app/` | `eurosim` | Osoba C | `eurosim::app` |
| Atrapy do testów | `tests/support/` | `eurosim_test_support` | wszyscy | `eurosim::testing` |

### 2.1 Kierunek zależności (NIE WOLNO go łamać)

```
app → montecarlo, report, io, model, tournament
montecarlo → core (w tym interfejs ITournament)
report → montecarlo (tylko Stats/wyniki), core
tournament → core (tylko przez IMatchSimulator, IRatingUpdater)
model → core
io → core
core → nic (tylko biblioteka standardowa)
```

- `tournament` **nie** includuje niczego z `model/` — zna tylko interfejsy z `core`.
- `montecarlo` **nie** includuje niczego z `tournament/` — zna tylko interfejs `ITournament` z `core`, a konkretną implementację (`Euro24Tournament`) wstrzykuje mu `app`.
- Zależność „w górę” lub „w bok” = błąd architektury. Jeśli wydaje się konieczna — zapytaj.

### 2.2 Zmiany w `src/core/`

`core/` to kontrakt między trzema osobami. Agent **nie zmienia** `core/` z własnej inicjatywy.
Jeśli zadanie tego wymaga: opisz osobie proponowaną zmianę (co, dlaczego, kogo dotyczy) i poczekaj na decyzję.
PR zmieniający `core/` wymaga akceptacji **obu** pozostałych osób.

---

## 3. Budowanie i testy

```bash
cmake --preset debug          # konfiguracja (Debug, testy włączone)
cmake --build --preset debug  # budowanie
ctest --preset debug          # wszystkie testy
ctest --preset debug -R tournament   # testy jednego modułu
cmake --preset release && cmake --build --preset release   # do pomiarów wydajności
```

Przed oddaniem pracy **zawsze** uruchom pełne `ctest` i pokaż wynik. „Powinno działać” to nie jest wynik.

---

## 4. Styl kodu C++

### 4.1 Standard i narzędzia
- **C++20**. Bez rozszerzeń kompilatora. Kod musi się kompilować na **MSVC, GCC i Clang**.
- Formatowanie: **`.clang-format` w repo jest jedynym źródłem prawdy**. Formatuj tylko pliki, które zmieniasz.
- Ostrzeżenia: `-Wall -Wextra -Wpedantic` / `/W4`, w CI traktowane jako błędy. Nie wyciszaj ostrzeżeń pragmami — popraw kod.

### 4.2 Nazewnictwo

| Element | Konwencja | Przykład |
|---|---|---|
| Typy (klasy, struktury, enumy, aliasy) | `PascalCase` | `MatchResult`, `TeamId` |
| Interfejsy | `I` + `PascalCase` | `IMatchSimulator` |
| Funkcje i metody | `camelCase` | `simulateMatch()`, `winner()` |
| Zmienne lokalne i parametry | `camelCase` | `goalsA`, `matchNumber` |
| Pola publiczne struktur | `camelCase` | `team.currentElo` |
| Pola prywatne klas | `camelCase_` (podkreślnik na końcu) | `teams_`, `rng_` |
| Stałe (`constexpr`, `const` globalne) | `kPascalCase` | `kGroupCount`, `kDefaultHostBonus` |
| Wartości enumów | `PascalCase` | `Stage::RoundOf16` |
| Namespace | `snake_case` | `eurosim::tournament` |
| Pliki | `snake_case` | `match_model.hpp`, `group_table.cpp` |
| Testy (pliki) | `<plik>_test.cpp` | `group_table_test.cpp` |

Nazwy w kodzie i komentarze w kodzie — **po angielsku**. Dokumentacja w `docs/` — po polsku.

### 4.3 Pliki i nagłówki
- Nagłówki `.hpp`, źródła `.cpp`. Zawsze `#pragma once`.
- Publiczne nagłówki modułu: `src/<moduł>/include/eurosim/<moduł>/*.hpp`; prywatne: `src/<moduł>/*.hpp`.
- Include w kodzie: `#include "eurosim/core/team.hpp"` (pełna ścieżka od `include/`).
- Kolejność include'ów (oddzielone pustą linią): własny nagłówek pliku `.cpp` → nagłówki projektu → biblioteki zewnętrzne → biblioteka standardowa.
- Jedna główna klasa = jedna para plików. Plik dłuższy niż ~400 linii to sygnał, żeby go podzielić.
- **Nigdy** `using namespace` w nagłówku. W `.cpp` dozwolone tylko wewnątrz funkcji lub dla własnych namespace'ów.

### 4.4 Zasady języka
- **RAII, zero gołego `new`/`delete`.** Własność: `std::unique_ptr`; współdzielenie tylko gdy naprawdę potrzebne.
- Przekazywanie: małe typy (`int`, `TeamId`, `double`) przez wartość; duże przez `const&`; widoki przez `std::span` / `std::string_view`.
- **`const` wszędzie, gdzie się da.** Metody, które nie zmieniają obiektu — `const`.
- `[[nodiscard]]` na funkcjach zwracających wynik, którego zignorowanie jest błędem (np. `play()`, `parse…()`).
- `enum class`, nigdy gołe `enum`.
- Stałe zamiast „magicznych liczb”: `kQuartersPerMatch = 6`, nie `6` w środku wzoru.
- Kontenery: `std::vector` domyślnie, `std::array` dla stałych rozmiarów (np. 6 grup, 4 drużyny), `std::map` gdy potrzebny porządek, `std::unordered_map` gdy nie.
- Bez makr poza include guardami / `#pragma once`. Zamiast makr: `constexpr`, szablony, funkcje `inline`.
- Bez zmiennych globalnych z mutowalnym stanem. Bez singletonów.

### 4.5 Losowość — zasady twarde
- **Każda losowość idzie przez `eurosim::core::Rng`.** Zakazane: `rand()`, `std::random_device` (poza jednym miejscem w CLI, gdy użytkownik nie podał seeda), rozkłady z `<random>` (`std::poisson_distribution`, `std::normal_distribution`, …) — dają różne wyniki na MSVC i GCC.
- `Rng` jest przekazywany jako parametr `Rng&`. Nikt nie trzyma własnego generatora.
- Testy używają stałych seedów — test, który czasem przechodzi, a czasem nie, jest błędny.

### 4.6 Współbieżność
- Wątki tworzy **wyłącznie** `montecarlo`. `model` i `tournament` nie wiedzą, że istnieją wątki.
- Dlatego implementacje `IMatchSimulator`, `IRatingUpdater`, `ITournament` muszą być **bezstanowe w `const` metodach** (żadnego `mutable`, żadnych cache'y) — jeden obiekt jest współdzielony przez wiele wątków.
- Stan jednego przebiegu (`TeamState`, `Rng`) żyje na stosie wątku i jest przekazywany parametrami.

### 4.7 Błędy
- Błędne dane wejściowe (plik, CLI, niespójny scenariusz) → wyjątek `eurosim::core::InputError` z czytelnym komunikatem (plik, numer linii, co jest nie tak). Łapany tylko w `main`.
- Złamanie niezmiennika programu (bug) → `assert` z `<cassert>`. Nie rzucamy wyjątków z gorącej pętli symulacji.
- Nie zwracamy kodów błędów typu `-1`. Gdy brak wartości jest normalny — `std::optional`.

### 4.8 Komentarze i dokumentacja w kodzie
- Każdy publiczny typ i funkcja w nagłówku `include/` ma komentarz `///` (styl Doxygen): co robi, założenia, jednostki.
- Komentarze wyjaśniają **dlaczego**, nie **co**. Odwołania do regulaminu cytuj z numerem artykułu: `// UEFA EURO 2024 regulations, art. 18.01 (b)`.
- Zostawione `TODO` musi mieć autora i powód: `// TODO(osoba-b): handle art. 18.01 (g) shoot-out case`.

### 4.9 Przykład wzorcowy

```cpp
// src/model/include/eurosim/model/poisson_match_model.hpp
#pragma once

#include "eurosim/core/match.hpp"
#include "eurosim/core/rng.hpp"
#include "eurosim/model/model_params.hpp"

namespace eurosim::model {

/// Simulates a match by drawing each team's goals from an independent
/// Poisson distribution whose mean depends on the effective Elo difference.
class PoissonMatchModel final : public core::IMatchSimulator {
public:
    explicit PoissonMatchModel(ModelParams params);

    [[nodiscard]] core::MatchResult play(const core::MatchContext& context,
                                         int matchNumber,
                                         core::Rng& rng) const override;

private:
    [[nodiscard]] double expectedGoals(double eloDifference) const;

    ModelParams params_;
};

}  // namespace eurosim::model
```

---

## 5. Testy

- Framework: **Catch2 v3**. Każdy moduł ma swój katalog `tests/<moduł>/`.
- **Najpierw test, potem kod** (TDD) dla logiki: tie-breakery, drabinka, ELO, parser, statystyki.
- Nazwa testu opisuje zachowanie: `TEST_CASE("Head-to-head points break a two-way tie", "[tournament][tiebreak]")`.
- Tagi: `[moduł]` obowiązkowo, plus temat (`[tiebreak]`, `[calibration]`, `[determinism]`). Testy wolne (>1 s) dodatkowo `[slow]`.
- Moduł testujemy w izolacji, używając atrap z `tests/support/` (`ScriptedMatchSimulator`, `FakeTournament`). Nie dopisuj własnej atrapy, jeśli pasuje istniejąca — rozbuduj wspólną.
- Testy statystyczne (kalibracja, rozkłady) mają stały seed i jawnie zapisaną tolerancję.
- Nowy błąd = najpierw test, który go odtwarza, potem poprawka.

---

## 6. Git i współpraca

### 6.1 Autorstwo commitów — WAŻNE
- **Commity są autorstwa osoby, która wykonuje pracę**, nie agenta AI. Commit idzie z konfiguracji git tej osoby (`user.name`, `user.email`).
- **Nie dodawaj** do commitów ani PR-ów żadnych dopisków o AI: żadnego `Co-Authored-By: Claude …`, `Generated with Claude Code`, `🤖`, ani podobnych stopek innych narzędzi.
- **Nie zmieniaj** `git config` (nazwy, e-maila, podpisywania) i nie używaj `--author`.
- Agent commituje tylko wtedy, gdy osoba o to poprosi. Nigdy nie pushuje bez prośby. Nigdy nie robi `push --force` na `main`.

### 6.2 Gałęzie
- `main` jest chroniony — zmiany tylko przez Pull Request z zielonym CI.
- Gałęzie: `<typ>/<moduł>-<krótki-opis>`, np. `feature/tournament-tiebreakers`, `fix/model-penalty-loop`, `docs/analysis-diagrams`.
- Przed PR: `git rebase main` (nie merge `main` do gałęzi).

### 6.3 Wiadomości commitów — Conventional Commits, po angielsku

```
<type>(<scope>): <opis w trybie rozkazującym, małą literą, bez kropki>

[opcjonalnie: dlaczego, nie co — max ~72 znaki na linię]
```

- `type`: `feat`, `fix`, `test`, `refactor`, `docs`, `build`, `ci`, `chore`, `perf`.
- `scope`: nazwa modułu: `core`, `io`, `model`, `tournament`, `montecarlo`, `report`, `app`, `data`, `docs`.
- Przykłady: `feat(tournament): add head-to-head tiebreaker`, `test(model): add Elo calibration test`, `fix(montecarlo): make chunk seeding independent of thread count`.
- Jeden commit = jedna logiczna zmiana. Nie mieszaj formatowania z logiką.

### 6.4 Pull Requesty
- Małe PR-y (orientacyjnie < 400 linii zmian bez testów). Jeden PR = jedna funkcjonalność.
- Wypełnij szablon `.github/pull_request_template.md`.
- Recenzent: właściciel modułu (jeśli to nie ty) albo dowolna inna osoba; dla `core/` — obie pozostałe osoby.

---

## 7. Dane

- Dane leżą w `data/`. Każda liczba pochodząca z zewnątrz (ELO, wyniki meczów) ma źródło i datę w `data/README.md`.
- Agent **nie wymyśla** danych (ELO, wyników, tabel UEFA). Jeśli ich nie ma — zostaw jasno oznaczone miejsce i powiedz o tym osobie.
- Tabele regulaminowe (terminarz, drabinka, 15 kombinacji trzecich miejsc) przepisujemy z oficjalnych dokumentów UEFA i podajemy źródło w komentarzu.

---

## 8. Definition of Done (lista kontrolna przed PR)

- [ ] Kod jest w swoim module i nie łamie kierunku zależności (sekcja 2.1).
- [ ] `core/` niezmieniony — albo zmiana uzgodniona z całym zespołem.
- [ ] Nowa logika ma testy; `ctest` przechodzi w całości (wynik pokazany).
- [ ] Brak nowych ostrzeżeń kompilatora; kod sformatowany `clang-format`.
- [ ] Publiczne API ma komentarze `///`.
- [ ] Losowość tylko przez `core::Rng`; brak stanu mutowalnego w obiektach współdzielonych przez wątki.
- [ ] Jeśli zmieniło się zachowanie lub architektura — zaktualizowane `docs/analysis/` (i diagramy).
- [ ] Commit(y) w formacie Conventional Commits, **autorstwa osoby, bez stopek AI**.

---

## 9. Czego agent NIE robi

- Nie zmienia `core/`, root `CMakeLists.txt`, CI ani tego pliku bez wyraźnej zgody osoby.
- Nie dodaje nowych zależności zewnętrznych (bibliotek) bez zgody zespołu.
- Nie edytuje modułów innych osób „przy okazji”. Jeśli widzi tam błąd — zgłasza go osobie.
- Nie przeformatowuje ani nie refaktoryzuje kodu, którego zadanie nie dotyczy.
- Nie wyłącza i nie osłabia testów, żeby przeszły.
- Nie zgaduje regulaminu UEFA — pyta albo zostawia oznaczone `TODO` ze źródłem do sprawdzenia.

# Dokumentacja analityczna — EuroSim

Dokumentacja dla ludzi i agentów AI. Uzupełnia [dokument projektowy](../2026-12-08-euro-sim-design.md)
o słownik pojęć, wymagania z identyfikatorami i diagramy.

Diagramy są w **Mermaid** (tekst w blokach ```` ```mermaid ````). GitHub i VS Code (rozszerzenie *Markdown Preview Mermaid Support*)
renderują je automatycznie. Wszystkie diagramy na jednej stronie: `python tools/render_diagrams.py` → otwórz `docs/analysis/diagrams.html`.

| Plik | Co zawiera |
|---|---|
| [README.md](README.md) | słownik, aktorzy i przypadki użycia, wymagania (FR/NFR) z mapowaniem na moduły i testy |
| [architecture.md](architecture.md) | kontekst systemu, moduły i zależności, diagramy klas, przepływ danych |
| [flows.md](flows.md) | sekwencja Monte Carlo, przebieg turnieju, symulacja meczu, tie-breakery, scenariusze, oś czasu |
| [tournament-format.md](tournament-format.md) | format Euro 2024: grupy, terminarz, drabinka, trzecie miejsca |
| [work-plan.md](work-plan.md) | podział pracy, kamienie milowe, harmonogram |

> **Zasada aktualności:** zmiana architektury, interfejsu w `core/` albo zachowania opisanego tutaj = aktualizacja tego katalogu w tym samym PR.

---

## 1. Słownik pojęć

| Pojęcie | Znaczenie | W kodzie |
|---|---|---|
| **Drużyna** | reprezentacja narodowa biorąca udział w turnieju; dane wejściowe, niezmienne | `core::Team` |
| **ELO** | liczbowa siła drużyny wg World Football Elo Ratings; różnica 400 pkt ≈ 10:1 szans | `Team::elo` |
| **Siła efektywna** | ELO w danym meczu: bieżące ELO + forma + premia gospodarza | liczona w `model` |
| **Forma** | losowe przesunięcie siły drużyny, stałe przez jeden symulowany turniej, ~ N(0, volatility) | `TeamState::formOffset` |
| **Dynamiczne ELO** | aktualizacja ELO drużyny po każdym meczu w obrębie jednego przebiegu | `IRatingUpdater` |
| **Premia gospodarza** | +100 ELO dla gospodarza turnieju (Niemcy w 2024) | `Team::isHost`, `hostBonus` |
| **λ (lambda)** | oczekiwana liczba goli drużyny w meczu | `expectedGoals()` |
| **Model meczu** | algorytm zamieniający siły drużyn na wynik (Poisson / kwadransowy) | `IMatchSimulator` |
| **Przebieg** (run) | jedna pełna symulacja turnieju — 51 meczów | `ITournament::run()` |
| **Paczka** (chunk) | grupa kolejnych przebiegów z jednym ziarnem RNG; jednostka pracy wątku | `montecarlo` |
| **Ziarno** (seed) | liczba inicjująca generator; ten sam seed → te same wyniki | `--seed` |
| **Wynik ustalony** | wynik meczu podany z pliku zamiast symulowany | `FixedResults` |
| **Scenariusz „co jeśli”** | symulacja z częścią wyników ustalonych | `--results` |
| **Punkt kontrolny** | moment turnieju (np. „po 2. kolejce”), dla którego liczymy szanse na osi czasu | `--timeline` |
| **Tie-breaker** | kryterium rozstrzygające kolejność drużyn z równą liczbą punktów (art. 18 regulaminu) | `tournament` |
| **Mecz bezpośredni** (h2h) | mecz między drużynami, które są ex aequo | `tournament` |
| **Trzecie miejsca** | 4 z 6 drużyn z 3. miejsc awansują do 1/8 | `tournament` |
| **Tabela 15 kombinacji** | tabela UEFA mówiąca, z kim grają awansujące 3. miejsca, zależnie od ich grup | `euro24_format` |
| **Statystyki** | liczniki zdarzeń zsumowane ze wszystkich przebiegów | `montecarlo::Stats` |

---

## 2. Aktorzy i przypadki użycia

```mermaid
flowchart LR
    U(["👤 Użytkownik<br/>(student / prowadzący)"])
    D[("📁 Pliki danych<br/>teams.csv, results.csv, model.ini")]

    subgraph EuroSim["EuroSim (CLI)"]
        UC1["UC1: Symuluj turniej<br/>N razy (Monte Carlo)"]
        UC2["UC2: Symuluj pojedynczy<br/>turniej ze szczegółami"]
        UC3["UC3: Symuluj scenariusz<br/>„co jeśli”"]
        UC4["UC4: Wygeneruj oś czasu<br/>szans"]
        UC5["UC5: Porównaj modele<br/>i ustawienia"]
        UC6["UC6: Zapisz raport<br/>CSV / JSON"]
    end

    U --> UC1
    U --> UC2
    U --> UC3
    U --> UC4
    U --> UC5
    UC1 -.include.-> UC6
    UC3 -.include.-> UC6
    UC4 -.include.-> UC6
    UC3 -.extend.-> UC1
    UC4 -.include.-> UC3
    D --> EuroSim
```

| ID | Przypadek użycia | Przykładowe wywołanie | Wynik |
|---|---|---|---|
| UC1 | Monte Carlo całego turnieju | `eurosim --teams data/teams_euro2024.csv --runs 100000` | tabela szans dla 24 drużyn + macierze grup |
| UC2 | Pojedynczy turniej | `eurosim --teams … --single --verbose --seed 7` | wszystkie 51 meczów, tabele grup, drabinka |
| UC3 | Scenariusz „co jeśli” | `eurosim --teams … --results data/after_md2.csv` | szanse przy ustalonych wynikach |
| UC4 | Oś czasu | `eurosim --teams … --results data/results_euro2024.csv --timeline` | `timeline.csv`: szanse w każdym punkcie kontrolnym |
| UC5 | Porównanie ustawień | `--model quarter`, `--static-elo`, `--config …` | ten sam raport dla innego modelu |
| UC6 | Eksport | `--out out/` | `stages.csv`, `group_positions.csv`, `finals.csv`, `r16_opponents.csv`, `report.json` |

---

## 3. Wymagania funkcjonalne

| ID | Wymaganie | Moduł | Weryfikacja (test) |
|---|---|---|---|
| FR-01 | Wczytanie 24 drużyn z CSV do `std::vector<Team>` + indeks `std::map<code, TeamId>` | io | parser: plik poprawny / błędne pliki |
| FR-02 | Walidacja danych wejściowych z komunikatem zawierającym numer linii | io | parser: każdy rodzaj błędu |
| FR-03 | Symulacja meczu z liczbą goli (0:0 możliwe) — model Poissona | model | rozkład, symetria, kalibracja |
| FR-04 | Model kwadransowy (6 × 15 min) | model | kalibracja |
| FR-05 | Dogrywka i rzuty karne w fazie pucharowej | model | karne zawsze rozstrzygnięte |
| FR-06 | Forma drużyny ~ N(0, volatility) losowana raz na przebieg | model / montecarlo | średnia i odchylenie formy |
| FR-07 | Premia gospodarza | model | przypadek z gospodarzem |
| FR-08 | Dynamiczne ELO po każdym meczu (wyłączalne `--static-elo`) | model / tournament | ręcznie policzone przypadki |
| FR-09 | Terminarz fazy grupowej z numeracją UEFA 1–36 | tournament | zgodność z oficjalnym terminarzem |
| FR-10 | Tabela grupy z tie-breakerami art. 18 (z opisanymi uproszczeniami) | tournament | 2-, 3-drużynowe remisy, rekurencja |
| FR-11 | Ranking 3. miejsc i przydział wg tabeli 15 kombinacji | tournament | wszystkie 15 kombinacji, przypadek 2024 |
| FR-12 | Drabinka 1/8 → finał z numeracją 37–51 | tournament | integracja z prawdziwymi wynikami 2024 |
| FR-13 | Monte Carlo N przebiegów, wielowątkowo | montecarlo | spójność statystyk |
| FR-14 | Prawdopodobieństwa: 1/8, 1/4, 1/2, finał, tytuł, miejsca w grupie, awans z 3. miejsca | montecarlo | sumy = 1 |
| FR-15 | Przedziały ufności 95% | montecarlo / report | wzór |
| FR-16 | Najczęstsze finały i rywale w 1/8 | montecarlo | przypadek kontrolowany atrapą |
| FR-17 | Scenariusz „co jeśli” z walidacją spójności | io / montecarlo / tournament | wszystkie ustalone → P=1; niespójny → błąd |
| FR-18 | Oś czasu szans po kolejkach i rundach | montecarlo | liczba punktów kontrolnych, monotoniczność ustaleń |
| FR-19 | Raport: konsola, CSV, JSON | report | format plików |
| FR-20 | CLI z opcjami z sekcji 6.9 dokumentu projektowego | app | test uruchomienia |

## 4. Wymagania niefunkcjonalne

| ID | Wymaganie | Jak sprawdzamy |
|---|---|---|
| NFR-01 | **Determinizm**: ten sam seed → identyczne wyniki niezależnie od liczby wątków | test `[determinism]`: 1 vs 8 wątków |
| NFR-02 | **Przenośność wyników** („best effort”): własne rozkłady w `Rng` zamiast `<random>`; dopuszczalne różnice na ostatnim bicie `std::exp`/`std::log` między MSVC a GCC | review kodu: brak rozkładów z `<random>` |
| NFR-03 | **Wydajność**: 100 000 przebiegów < 10 s na 8 wątkach (Release) | pomiar ręczny / test `[slow]` |
| NFR-04 | **Modularność**: moduły zależą tylko „w dół” (patrz [architecture.md](architecture.md)) | review + struktura targetów CMake |
| NFR-05 | **Jakość**: kompilacja bez ostrzeżeń (`/W4`, `-Wall -Wextra -Wpedantic`) | CI |
| NFR-06 | **Testowalność**: każdy moduł testowalny w izolacji przez atrapy | `tests/support/` |
| NFR-07 | **Czytelność błędów**: błąd danych → komunikat z plikiem i linią, kod wyjścia ≠ 0 | testy io / app |

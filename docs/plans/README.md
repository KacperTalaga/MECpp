# Plany implementacji — EuroSim

| Plan | Kto | Kiedy | Zadania |
|---|---|---|---|
| [M0 — fundament](2026-12-08-m0-foundation.md) | **wszyscy** | najpierw, ~1 tydzień | szkielet CMake + CI, `core/` (typy, `Rng`, interfejsy), atrapy testowe |
| [Osoba A — dane i model](2026-12-08-person-a-io-model.md) | Osoba A | po M0 | A1–A9: parsery CSV/config, modele meczu, karne, ELO, dane Euro 2024 |
| [Osoba B — turniej](2026-12-08-person-b-tournament.md) | Osoba B | po M0 | B1–B7: format, tie-breakery, 3. miejsca, drabinka, `Euro24Tournament`, walidacja |
| [Osoba C — Monte Carlo, raporty, CLI](2026-12-08-person-c-montecarlo-report-app.md) | Osoba C | po M0 | C1–C7: statystyki, runner, oś czasu, raporty, program `eurosim` |

Spec: [docs/2026-12-08-euro-sim-design.md](../2026-12-08-euro-sim-design.md) · Zasady: [AGENTS.md](../../AGENTS.md) · Diagramy: [docs/analysis/](../analysis/README.md)

## Kolejność i zależności

Po M0 trzy plany idą **równolegle** — każdy testuje się na atrapach z `tests/support/`. Jedyne punkty styku to integracja (M2):

```mermaid
flowchart LR
    M0["M0<br/>fundament<br/>(wszyscy)"]

    subgraph A["Osoba A"]
        A1["A1 drużyny CSV"] --> A2["A2 wyniki CSV"] --> A3["A3 config + ModelParams"] --> A4["A4 siła, λ"] --> A5["A5 karne"] --> A6["A6 Poisson"] --> A7["A7 ELO"] --> A8["A8 kwadransowy"] --> A9["A9 dane 2024"]
    end
    subgraph B["Osoba B"]
        B1["B1 format"] --> B2["B2 tie-breakery"] --> B3["B3 3. miejsca"] --> B4["B4 drabinka"] --> B5["B5 run()"] --> B6["B6 validate()"]
    end
    subgraph C["Osoba C"]
        C1["C1 Stats"] --> C2["C2 Runner"] --> C3["C3 oś czasu"] --> C4["C4 konsola"] --> C5["C5 CSV"]
    end

    M0 --> A1 & B1 & C1
    A2 & A6 & A7 & A9 --> B7["B7 test: prawdziwe<br/>Euro 2024 (M2)"]
    B6 --> B7
    A8 & A9 & B6 & C5 --> C6["C6 program eurosim<br/>(M2)"]
    B7 --> C6
    C6 --> C7["C7 JSON<br/>(COULD)"]
```

## Priorytety przy braku czasu

Z planów można wyciąć (od końca): **C7** (JSON), **A8** (model kwadransowy), **C3** + timeline w C6 (oś czasu). Reszta to MUST/SHOULD ze specu.
Cele dodatkowe ze specu (sekcja 10: zmęczenie po dogrywce, backtest, wykres osi czasu, Euro 2028) **nie są** zaplanowane — osobne plany, jeśli zostanie czas.

## Jak pracować z planem (człowiek + agent)

1. Gałąź `feature/<moduł>-<zadanie>` z aktualnego `main`.
2. Agent dostaje: AGENTS.md + swój plan + numer zadania. Wykonuje kroki po kolei (test → FAIL → implementacja → PASS).
3. Kroki oznaczone **(człowiek)** wymagają danych z oficjalnych źródeł — agent ich nie wymyśla.
4. Commit robi osoba (Conventional Commits, bez stopek AI), PR z szablonem i zielonym CI.

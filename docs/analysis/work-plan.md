# Plan pracy — EuroSim

Powiązane: [README](README.md) · [architecture.md](architecture.md) · [AGENTS.md](../../AGENTS.md)

## 1. Kto za co odpowiada

```mermaid
flowchart TB
    subgraph A["👤 Osoba A — dane i model"]
        a1["io/: TeamsCsvReader,<br/>ResultsCsvReader, ConfigReader"]
        a2["model/: PoissonMatchModel,<br/>QuarterHourMatchModel"]
        a3["model/: PenaltyShootoutModel,<br/>EloRatingUpdater"]
        a4["data/: ELO 24 drużyn,<br/>kalibracja μ, β"]
    end
    subgraph B["👤 Osoba B — turniej"]
        b1["GroupTable + tie-breakery"]
        b2["ThirdPlaceRanking +<br/>tabela 15 kombinacji"]
        b3["Bracket, faza pucharowa"]
        b4["Euro24Tournament::run / validate"]
    end
    subgraph C["👤 Osoba C — Monte Carlo, raport, CLI"]
        c1["Runner (wątki, paczki, seedy)"]
        c2["Stats, przedziały ufności"]
        c3["Timeline, scenariusze"]
        c4["report/, app/ (CLI)"]
    end
    subgraph S["👥 Wspólne"]
        s1["core/ (kontrakt)"]
        s2["CMake, CI, .clang-format"]
        s3["tests/support/ (atrapy)"]
        s4["docs/, prezentacja"]
    end

    classDef ownerA fill:#dbeafe,stroke:#1d4ed8,color:#1e3a8a
    classDef ownerB fill:#dcfce7,stroke:#15803d,color:#14532d
    classDef ownerC fill:#fef3c7,stroke:#b45309,color:#78350f
    classDef shared fill:#f1f5f9,stroke:#475569,color:#0f172a
    class a1,a2,a3,a4 ownerA
    class b1,b2,b3,b4 ownerB
    class c1,c2,c3,c4 ownerC
    class s1,s2,s3,s4 shared
```

## 2. Jak praca równoległa się nie blokuje

Każda osoba testuje swój moduł na **atrapach** zamiast czekać na pozostałych:

```mermaid
flowchart LR
    subgraph M1["M1 — praca w izolacji"]
        direction TB
        A["Osoba A<br/>model/ ⟵ testy na prawdziwym Rng"]
        B["Osoba B<br/>tournament/ ⟵ ScriptedMatchSimulator<br/>(zwraca zadane wyniki)"]
        C["Osoba C<br/>montecarlo/ ⟵ FakeTournament<br/>(zwraca losowy, ale poprawny outcome)"]
    end
    subgraph M2["M2 — integracja"]
        I["app/main.cpp łączy prawdziwe moduły<br/>test integracyjny: prawdziwe Euro 2024"]
    end
    core["M0: zamrożony core/"] --> A & B & C
    A --> I
    B --> I
    C --> I
```

## 3. Kamienie milowe

> Daty są **przykładowe** (start 14.12.2026, tygodniowe etapy) — dostosujcie je do terminu oddania projektu.

```mermaid
gantt
    title EuroSim — harmonogram (daty przykładowe)
    dateFormat YYYY-MM-DD
    axisFormat %d.%m

    section Wspólne
    M0 szkielet CMake, CI, core/      :m0, 2026-12-14, 7d
    M2 integracja                     :m2, 2027-01-04, 7d
    M4 dokumentacja i prezentacja     :m4, 2027-01-20, 7d

    section Osoba A
    io — parser CSV i config           :a1, after m0, 5d
    model — Poisson, karne, ELO        :a2, after a1, 9d
    model — kwadransowy, kalibracja    :a3, after a2, 7d
    data — ELO 24 drużyn               :a4, after a3, 5d

    section Osoba B
    GroupTable + tie-breakery         :b1, after m0, 7d
    3. miejsca, 15 kombinacji         :b2, after b1, 5d
    drabinka, faza pucharowa          :b3, after b2, 5d
    validate + scenariusze w KO       :b4, after m2, 7d

    section Osoba C
    Runner, Stats, determinizm        :c1, after m0, 7d
    raport konsola + CSV, CLI         :c2, after c1, 7d
    scenariusze, oś czasu, JSON       :c3, after m2, 9d
```

| Kamień | Co musi działać (definicja ukończenia) |
|---|---|
| **M0** | `cmake --preset debug && ctest` przechodzi na Windows i Linux w CI; `core/` zrecenzowany przez wszystkich i zamrożony; atrapy w `tests/support/` |
| **M1** | każdy moduł przechodzi własne testy na atrapach |
| **M2** | `eurosim --single --verbose` gra cały turniej; test integracyjny „prawdziwe Euro 2024” przechodzi; `eurosim --runs 100000` daje tabelę szans |
| **M3** | scenariusze, oś czasu, CSV/JSON, analizy ścieżki, model kwadransowy skalibrowany |
| **M4** | README z instrukcją, dokumentacja uproszczeń, wykresy, prezentacja |

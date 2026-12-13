# Architektura — EuroSim

Powiązane: [README](README.md) · [flows.md](flows.md) · [tournament-format.md](tournament-format.md) · [dokument projektowy](../2026-12-08-euro-sim-design.md)

## 1. Kontekst systemu

Co wchodzi do programu, co z niego wychodzi.

```mermaid
flowchart LR
    user(["👤 Użytkownik"])
    subgraph inputs["Wejście (data/)"]
        teams["teams_euro2024.csv<br/>24 drużyny, ELO, grupy"]
        results["results_*.csv<br/>wyniki ustalone (opcjonalnie)"]
        config["model.ini<br/>parametry modelu"]
    end
    app["⚙️ eurosim<br/>(aplikacja konsolowa C++20)"]
    subgraph outputs["Wyjście (out/)"]
        console["🖥️ tabele w konsoli"]
        csv["📄 CSV<br/>stages, group_positions,<br/>finals, r16_opponents, timeline"]
        json["📄 report.json"]
    end
    plot["📈 tools/plot_timeline.py<br/>(opcjonalnie)"]

    user -- "argumenty CLI" --> app
    teams --> app
    results --> app
    config --> app
    app --> console
    app --> csv
    app --> json
    csv --> plot
```

## 2. Moduły i zależności

Każdy blok to osobny target CMake. **Strzałka = „zależy od / includuje”. Strzałki idą tylko w dół.**
Kolor = właściciel (A — dane i model, B — turniej, C — Monte Carlo, raport i CLI, szary — wspólne).

```mermaid
flowchart TB
    app["<b>app/</b><br/>eurosim (main, CLI)<br/>składa obiekty i wstrzykuje zależności"]
    mc["<b>montecarlo/</b><br/>Runner, Stats, Scenario, Timeline"]
    report["<b>report/</b><br/>ConsoleReport, CsvReport, JsonReport"]
    tour["<b>tournament/</b><br/>Euro24Tournament, GroupTable,<br/>ThirdPlaceRanking, Bracket"]
    model["<b>model/</b><br/>PoissonMatchModel, QuarterHourMatchModel,<br/>PenaltyShootoutModel, EloRatingUpdater"]
    io["<b>io/</b><br/>TeamsCsvReader, ResultsCsvReader,<br/>ConfigReader"]
    core["<b>core/</b><br/>Team, MatchResult, TeamState, Stage,<br/>IMatchSimulator, IRatingUpdater, ITournament,<br/>FixedResults, TournamentOutcome, Rng, InputError"]
    support["<b>tests/support/</b><br/>ScriptedMatchSimulator, FakeTournament"]

    app --> mc
    app --> report
    app --> tour
    app --> model
    app --> io
    mc --> core
    report --> mc
    report --> core
    tour --> core
    model --> core
    io --> core
    support -.-> core

    classDef ownerA fill:#dbeafe,stroke:#1d4ed8,color:#1e3a8a
    classDef ownerB fill:#dcfce7,stroke:#15803d,color:#14532d
    classDef ownerC fill:#fef3c7,stroke:#b45309,color:#78350f
    classDef shared fill:#f1f5f9,stroke:#475569,color:#0f172a
    class model,io ownerA
    class tour ownerB
    class mc,report,app ownerC
    class core,support shared
```

**Kluczowa zasada — odwrócenie zależności:** `tournament` nie wie o `model`, a `montecarlo` nie wie o `tournament`.
Znają tylko interfejsy z `core`. Konkretne obiekty tworzy i łączy `app`:

```mermaid
flowchart LR
    subgraph app["app/main.cpp — składanie obiektów"]
        direction TB
        a1["teams = io::readTeams(…)"]
        a2["matchModel = model::PoissonMatchModel(params)"]
        a3["elo = model::EloRatingUpdater(params)"]
        a4["tournament = tournament::Euro24Tournament(teams, matchModel, elo)"]
        a5["runner = montecarlo::Runner(tournament, options)"]
        a6["stats = runner.run(fixedResults)"]
        a7["report::write(stats, …)"]
        a1 --> a2 --> a3 --> a4 --> a5 --> a6 --> a7
    end
```

## 3. Diagram klas — `core/` (kontrakt między osobami)

```mermaid
classDiagram
    direction LR

    class Team {
        <<struct>>
        +TeamId id
        +string code
        +string name
        +char group
        +int groupPosition
        +double elo
        +bool isHost
        +double volatility
        +double penaltySkill
    }

    class TeamState {
        <<struct>>
        +double currentElo
        +double formOffset
    }

    class Stage {
        <<enumeration>>
        Group
        RoundOf16
        QuarterFinal
        SemiFinal
        Final
    }

    class PenaltyShootout {
        <<struct>>
        +int goalsA
        +int goalsB
    }

    class MatchResult {
        <<struct>>
        +int matchNumber
        +Stage stage
        +TeamId teamA
        +TeamId teamB
        +int goalsA
        +int goalsB
        +bool extraTime
        +optional~PenaltyShootout~ penalties
        +isDraw() bool
        +winner() TeamId
    }

    class MatchContext {
        <<struct>>
        +const Team& a
        +const Team& b
        +const TeamState& stateA
        +const TeamState& stateB
        +Stage stage
        +bool knockout
    }

    class IMatchSimulator {
        <<interface>>
        +play(MatchContext, int matchNumber, Rng&) MatchResult
    }

    class IRatingUpdater {
        <<interface>>
        +initialState(Team, Rng&) TeamState
        +update(MatchResult, Team a, Team b, TeamState& sa, TeamState& sb) void
    }

    class FixedResults {
        <<struct>>
        +map~int, MatchResult~ byMatchNumber
    }

    class TournamentOutcome {
        <<struct>>
        +TeamId groupStandings[6][4]
        +TeamId qualifiedThirds[4]
        +vector~MatchResult~ matches
        +Stage reached[24]
        +TeamId champion
    }

    class ITournament {
        <<interface>>
        +validate(FixedResults) void
        +run(FixedResults, Rng&) TournamentOutcome
    }

    class Rng {
        -mt19937_64 engine_
        +Rng(uint64 seed)
        +nextU64() uint64
        +uniform01() double
        +bernoulli(double p) bool
        +poisson(double lambda) int
        +normal(double mean, double sd) double
    }

    class InputError {
        <<exception>>
        +file() string
        +line() int
        +what() string
    }

    MatchResult --> Stage
    MatchResult --> PenaltyShootout
    MatchContext --> Team
    MatchContext --> TeamState
    IMatchSimulator ..> MatchContext : uses
    IMatchSimulator ..> MatchResult : creates
    IMatchSimulator ..> Rng : uses
    IRatingUpdater ..> TeamState : modifies
    ITournament ..> FixedResults : uses
    ITournament ..> TournamentOutcome : creates
    FixedResults o-- MatchResult
    TournamentOutcome o-- MatchResult
```

Poza klasami `core/` udostępnia: `TeamId = std::uint16_t`, stałe `kTeamCount`, `kGroupCount`, `kTeamsPerGroup`, `kGroupMatchCount`, `kMatchCount`, funkcje `groupIndex()` / `groupLetter()`, `stageOfMatch(matchNumber)`, tablicę `kTimelineCutoffs` (punkty osi czasu) oraz `splitMix64()` i `chunkSeed(seed, chunkIndex)` do wyznaczania seedów paczek Monte Carlo.

## 4. Diagram klas — `model/` i `io/` (Osoba A)

```mermaid
classDiagram
    direction TB

    class IMatchSimulator {
        <<interface>>
        +play(MatchContext, int, Rng&) MatchResult
    }
    class IRatingUpdater {
        <<interface>>
        +initialState(Team, Rng&) TeamState
        +update(...) void
    }

    class ModelParams {
        <<struct>>
        +double mu
        +double beta
        +double hostBonus
        +double eloK
        +double basePenaltyRate
        +bool dynamicElo
    }

    class StrengthCalculator {
        +effectiveElo(Team, TeamState) double
        +expectedGoals(double eloDiff) pair~double,double~
    }

    class PoissonMatchModel {
        -ModelParams params_
        -PenaltyShootoutModel penalties_
        +play(MatchContext, int, Rng&) MatchResult
    }

    class QuarterHourMatchModel {
        -ModelParams params_
        -PenaltyShootoutModel penalties_
        +play(MatchContext, int, Rng&) MatchResult
        -playQuarters(int count, ...) void
    }

    class PenaltyShootoutModel {
        +shoot(Team a, Team b, Rng&) PenaltyShootout
    }

    class EloRatingUpdater {
        -ModelParams params_
        +initialState(Team, Rng&) TeamState
        +update(...) void
        +expectedResult(double diff) double$
        +goalMultiplier(int goalDiff) double$
    }

    class TeamsCsvReader {
        +read(path) vector~Team~
    }
    class ResultsCsvReader {
        +read(path, teamIndex) FixedResults
    }
    class ConfigReader {
        +read(path) ModelParams
    }

    PoissonMatchModel ..|> IMatchSimulator
    QuarterHourMatchModel ..|> IMatchSimulator
    EloRatingUpdater ..|> IRatingUpdater
    PoissonMatchModel *-- PenaltyShootoutModel
    QuarterHourMatchModel *-- PenaltyShootoutModel
    PoissonMatchModel ..> StrengthCalculator
    QuarterHourMatchModel ..> StrengthCalculator
    ConfigReader ..> ModelParams
```

## 5. Diagram klas — `tournament/` (Osoba B)

```mermaid
classDiagram
    direction TB

    class ITournament {
        <<interface>>
        +validate(FixedResults) void
        +run(FixedResults, Rng&) TournamentOutcome
    }

    class Euro24Tournament {
        -const vector~Team~& teams_
        -const IMatchSimulator& matchSimulator_
        -const IRatingUpdater& ratingUpdater_
        +validate(FixedResults) void
        +run(FixedResults, Rng&) TournamentOutcome
        -playGroupStage(...) void
        -playKnockout(...) void
        -playOrTakeFixed(...) MatchResult
    }

    class Euro24Format {
        <<constants>>
        +kGroupSchedule
        +kRoundOf16Slots
        +kQuarterFinalPairs
        +kSemiFinalPairs
        +kThirdPlaceAllocation[15]
        +matchNumberFor(group, matchday, pair) int
    }

    class GroupTable {
        +addResult(MatchResult) void
        +standings() TeamId[4]
        -rankTied(teams, matches) vector~TeamId~
    }

    class StandingRow {
        <<struct>>
        +TeamId team
        +int played
        +int wins
        +int draws
        +int losses
        +int goalsFor
        +int goalsAgainst
        +points() int
        +goalDiff() int
    }

    class ThirdPlaceRanking {
        +rank(rows[6]) TeamId[4]
        +qualifiedGroups() string
    }

    class Bracket {
        +roundOf16(groupStandings, thirds) Fixture[8]
        +nextRound(winners) Fixture[]
    }

    Euro24Tournament ..|> ITournament
    Euro24Tournament ..> GroupTable : 6×
    Euro24Tournament ..> ThirdPlaceRanking
    Euro24Tournament ..> Bracket
    GroupTable *-- StandingRow
    Bracket ..> Euro24Format
    Euro24Tournament ..> Euro24Format
```

## 6. Diagram klas — `montecarlo/`, `report/`, `app/` (Osoba C)

```mermaid
classDiagram
    direction TB

    class RunnerOptions {
        <<struct>>
        +int64 runs
        +int threads
        +uint64 seed
        +int64 chunkSize
    }

    class Runner {
        -const ITournament& tournament_
        -RunnerOptions options_
        +run(FixedResults) Stats
        +options() RunnerOptions
    }

    class Stats {
        -reached_[team][stage]
        -groupPosition_[team][4]
        -advancedAsThird_[team]
        -map finals_
        -roundOf16Opponent_[team][team]
        +record(TournamentOutcome) void
        +merge(Stats) void
        +runs() int64
        +reachedCount(team, stage) int64
        +championCount(team) int64
        +groupPositionCount(team, place) int64
        +advancedAsThirdCount(team) int64
        +finals() map
        +roundOf16OpponentCount(team, opponent) int64
    }

    class Estimate {
        <<struct>>
        +double p
        +double ciLow
        +double ciHigh
    }

    class Timeline {
        <<functions>>
        +timelineCheckpoints(FixedResults) vector~Checkpoint~
        +resultsUpTo(FixedResults, int) FixedResults
        +runTimeline(Runner&, FixedResults) vector~TimelinePoint~
    }

    class ConsoleReport {
        <<functions>>
        +printSummary(out, Stats, teams) void
        +printGroups(out, Stats, teams) void
        +printTopFinals(out, Stats, teams, count) void
        +printRoundOf16Opponents(out, Stats, teams, team, count) void
        +printSingleTournament(out, TournamentOutcome, teams) void
    }
    class CsvReport {
        <<functions>>
        +writeCsvReports(dir, Stats, teams) void
        +writeTimelineCsv(dir, TimelinePoints, teams) void
    }
    class JsonReport {
        <<functions>>
        +writeJsonReport(file, Stats, teams, ReportMetadata) void
    }

    class chunkSeed {
        <<core function>>
        +chunkSeed(seed, chunkIndex) uint64
    }

    Runner --> RunnerOptions
    Runner ..> Stats : creates
    Runner ..> chunkSeed
    Stats ..> Estimate : estimate(count, runs)
    Timeline ..> Runner
    ConsoleReport ..> Stats
    CsvReport ..> Stats
    CsvReport ..> Timeline
    JsonReport ..> Stats
```

## 7. Przepływ danych

```mermaid
flowchart LR
    csvT[/"teams.csv"/] --> rT["io::TeamsCsvReader"] --> teams[("vector&lt;Team&gt;<br/>map&lt;code,TeamId&gt;")]
    csvR[/"results.csv"/] --> rR["io::ResultsCsvReader"] --> fixed[("FixedResults")]
    ini[/"model.ini"/] --> rC["io::ConfigReader"] --> params[("ModelParams")]

    fixed --> val["ITournament::validate<br/>(wołane przez Runner przed startem)"]
    teams --> run
    params --> run
    val --> run["montecarlo::Runner<br/>N przebiegów × ITournament::run"]
    run --> out[("TournamentOutcome<br/>× N")]
    out --> stats[("Stats<br/>(liczniki)")]
    stats --> rep["report::*"]
    rep --> c["konsola"]
    rep --> f[/"*.csv, report.json"/]
```

# EuroSim: symulator mistrzostw Europy w piłce nożnej, dokument projektowy

Data: 2026-12-08
Status: projekt do akceptacji

## 1. Cel i motywacja

Projekt zaliczeniowy z C++, temat nr 2 („Symulacja mistrzostw Europy w piłce nożnej”), zespół trzyosobowy.
Program symuluje cały turniej, czyli fazę grupową i fazę pucharową, a potem powtarza go metodą Monte Carlo (domyślnie 100 000 razy). Wynikiem są prawdopodobieństwa, że dana drużyna wyjdzie z grupy, dojdzie do kolejnych rund, zagra w finale i wygra turniej.

Projekt ma wyglądać profesjonalnie: modularna architektura, testy, CI, code review. Ma też być zbudowany tak, żeby **trzy osoby mogły pracować równolegle** i nie blokować się nawzajem.

Wyróżnik projektu, czyli „coś ciekawszego”, wybrany przez zespół:

- **Scenariusze „co jeśli”**: wczytanie już rozegranych (albo wymyślonych) meczów i zasymulowanie tylko reszty turnieju.
- **Oś czasu szans**: jak zmieniały się prawdopodobieństwa przed turniejem, po każdej kolejce i po każdej rundzie.
- **Analizy ścieżki**: najbardziej prawdopodobny finał, najczęstszy rywal w 1/8.
- **Dynamiczne ELO**: siła drużyny zmienia się w trakcie jednego symulowanego turnieju, zgodnie z wynikami.
- **Przewaga gospodarza**: gospodarz turnieju dostaje premię do siły.

## 2. Cele, nie-cele, anty-cele

### Cele
1. Drużyny są wczytywane z pliku CSV do kontenerów STL (`std::vector<Team>` oraz `std::map<std::string, TeamId>` jako indeks po kodzie). Tego wymaga temat.
2. Drużyna i wynik meczu są reprezentowane strukturami. Tego też wymaga temat.
3. Pełny format Euro 2024: 24 drużyny, 6 grup, awans 2 pierwszych drużyn i 4 najlepszych z trzecich miejsc, 1/8, 1/4, 1/2 i finał, z dogrywką i rzutami karnymi.
4. Wynik meczu jest symulowany jako liczba goli, nie tylko jako typ rozstrzygnięcia. Wynik 0:0 jest możliwy.
5. Dwa wymienne modele meczu: **kwadransowy** (zgodny z sugestią z tematu) i **Poissona**.
6. Monte Carlo jest wielowątkowe i **deterministyczne**: ten sam seed daje identyczne wyniki bez względu na liczbę wątków.
7. Wyniki to prawdopodobieństwa awansu do każdej fazy, macierz miejsc w grupie (dla każdej drużyny P(1.), P(2.), P(3.), P(4.)), P(awansu z 3. miejsca), najbardziej prawdopodobne finały i najczęstszy rywal w 1/8. Każda liczba ma 95% przedział ufności.
8. Scenariusze „co jeśli” oraz oś czasu, opisane wyżej.
9. Raport trafia do konsoli (czytelne tabele), do plików CSV (pod wykresy) i do pliku JSON (pełny zrzut).

### Nie-cele
- GUI, aplikacja webowa.
- Pobieranie danych z internetu w trakcie działania programu. Dane leżą w repozytorium.
- Symulacja na poziomie zawodników: kartki, kontuzje, składy.
- Kryterium fair play (punkty dyscyplinarne) w tie-breakerach. Zastępuje je ELO, patrz 6.3.
- Uniwersalny silnik dowolnych formatów turniejów („kierunek 3”). Format jest zaszyty w kodzie, ale w jednym miejscu (patrz 6.4), więc da się go później wymienić.

### Anty-cele (porażka, nawet jeśli program „działa”)
- Gruby `main.cpp`, w którym wszystko zależy od wszystkiego, przez co osoby blokują się nawzajem i mają konflikty w tych samych plikach.
- Wyniki, których nie da się powtórzyć, bo zależą od liczby wątków albo od kolejności ich wykonania.
- Błędny regulamin, przez który prawdziwe wyniki Euro 2024 dają inną tabelę albo inną drabinkę niż w rzeczywistości.
- Model, w którym drużyna o ELO wyższym o 300 punktów przegrywa częściej niż wygrywa, czyli model bez kalibracji.

## 3. Ograniczenia i decyzje technologiczne

| Obszar | Decyzja |
|---|---|
| Realizacja | zespół trzech osób pracujących równolegle (podział w sekcji 7) |
| Standard | C++20 |
| Build | CMake ≥ 3.21, presety (`CMakePresets.json`) |
| Zależności | pobierane przez `FetchContent`: **Catch2 v3** (testy), **CLI11** (argumenty), **nlohmann/json** (raport JSON) |
| Platformy | Windows (MSVC) i Linux (GCC/Clang). CI buduje na obu. |
| Styl | `.clang-format` (bazowo LLVM, wcięcie 4), ostrzeżenia `-Wall -Wextra -Wpedantic` / `/W4`, w CI warningi są błędami |
| Repozytorium | GitHub, gałąź `main` chroniona, praca na gałęziach `feature/*`, PR z co najmniej jednym review innej osoby |
| Dane bazowe | Euro 2024 (znany wynik, więc można zweryfikować regulamin i model) |

**Do potwierdzenia z prowadzącym:** czy wolno używać zewnętrznych bibliotek. Jeśli nie, Catch2 zastępuje prosty własny framework asercji, CLI11 ręczne parsowanie `argv`, a raport JSON trzeba pominąć. Gdy na maszynach laboratoryjnych nie ma internetu w czasie budowania, biblioteki kopiujemy do `third_party/` zamiast pobierać przez `FetchContent`. Architektura się nie zmienia.

### Priorytety (na wypadek braku czasu)

| Priorytet | Zakres |
|---|---|
| **MUST** (wymagania tematu) | wczytywanie z pliku, struktury `Team`/`MatchResult`, pełny format Euro 2024 z tie-breakerami, model Poissona z dogrywką i karnymi, Monte Carlo, P(wyjścia z grupy, finału, tytułu), raport w konsoli |
| **SHOULD** (wyróżnik projektu) | wielowątkowość z determinizmem, przewaga gospodarza, forma, dynamiczne ELO, scenariusze „co jeśli”, oś czasu, CSV, przedziały ufności, model kwadransowy |
| **COULD** | JSON, analizy ścieżki (finały, rywale w 1/8), cele dodatkowe z sekcji 10 |

## 4. Rozważane podejścia

1. **Scenariusze „co jeśli”, oś czasu i analizy ścieżki** (WYBRANE jako rdzeń). Efektowne na prezentacji, naturalnie dzielą się na moduły i wymuszają porządne API turnieju, bo turniej musi przyjąć częściowo ustalone wyniki.
2. **Realizm modelu**: dynamiczne ELO, przewaga gospodarza, zmęczenie po dogrywce, backtest na Euro 2024. **Z tego kierunku bierzemy dynamiczne ELO i przewagę gospodarza.** Zmęczenie i backtest to cele dodatkowe (patrz 10).
3. **Uniwersalny silnik turniejów** z formatem w pliku konfiguracyjnym. Odrzucony jako cel główny: dużo pracy w kodzie, który nie daje nowych wyników, i ryzyko przekombinowania. Zostaje furtka: format jest w jednym module.

## 5. Architektura

### 5.1 Moduły i zależności

```
                 ┌────────────────────────────┐
                 │  app/  (CLI: eurosim)      │  ← łączy wszystko (Osoba C)
                 └──────┬───────────┬─────────┘
                        │           │
          ┌─────────────▼──┐   ┌────▼─────────────────┐
          │ montecarlo/    │   │ report/              │  (Osoba C)
          │ runner, stats, │──►│ console, CSV, JSON   │
          │ scenario,      │   └──────────────────────┘
          │ timeline       │
          └──────┬─────────┘
                 │ używa: ITournament (interfejs)
          ┌──────▼─────────┐
          │ tournament/    │  grupy, tie-breakery, 3. miejsca,  (Osoba B)
          │                │  drabinka, faza pucharowa
          └──────┬─────────┘
                 │ używa: IMatchSimulator, IRatingUpdater (interfejsy)
   ┌─────────────▼──┐   ┌──────────────┐
   │ model/         │   │ io/          │  (Osoba A)
   │ match models,  │   │ CSV teams,   │
   │ penalties, ELO │   │ results,     │
   └──────┬─────────┘   │ config       │
          │             └──────┬───────┘
          └──────────┬─────────┘
               ┌─────▼──────┐
               │ core/      │  typy, interfejsy, Rng   (WSPÓLNE, zamrażane w M0)
               └────────────┘
```

Każdy katalog to osobny target CMake (`eurosim_core`, `eurosim_model`, `eurosim_io`, `eurosim_tournament`, `eurosim_montecarlo`, `eurosim_report`) oraz plik wykonywalny `eurosim`. **Zależności idą tylko w dół.** `tournament` nie zna konkretnych modeli meczu, a `montecarlo` nie zna szczegółów regulaminu.

### 5.2 Struktura repozytorium

```
eurosim/
├── CMakeLists.txt, CMakePresets.json, .clang-format, .github/workflows/ci.yml
├── .github/CODEOWNERS            # każdy moduł ma właściciela-recenzenta
├── data/
│   ├── teams_euro2024.csv        # drużyny + ELO przed turniejem
│   ├── results_euro2024.csv      # prawdziwe wyniki (do testów i dema „co jeśli”)
│   └── model.ini                 # parametry modelu (μ, β, K, host bonus, …)
├── src/
│   ├── core/        include/eurosim/core/*.hpp  (+ .cpp)
│   ├── io/
│   ├── model/
│   ├── tournament/
│   ├── montecarlo/
│   └── report/
├── app/main.cpp
├── tests/{core,io,model,tournament,montecarlo,report,integration}/
├── tools/plot_timeline.py        # opcjonalnie (patrz 10)
└── docs/
```

### 5.3 Typy wspólne (`core/`)

Szkic do doprecyzowania w M0. Nazwy pól mogą się zmienić, ale **pojęcia** zostają.

```cpp
using TeamId = std::uint16_t;              // indeks w std::vector<Team> (uint16, bo uint8 drukuje się jako znak)

struct Team {                              // dane wejściowe, niezmienne
    TeamId      id;
    std::string code;                      // "POL"
    std::string name;                      // "Poland"
    char        group;                     // 'A'..'F'
    int         groupPosition;             // 1..4, pozycja z losowania (A1, A2, …)
    double      elo;                       // ELO przed turniejem
    bool        isHost;
    double      volatility;                // odchylenie std. formy (w punktach ELO)
    double      penaltySkill;              // -1..+1, wpływ na skuteczność karnych
};

enum class Stage { Group, RoundOf16, QuarterFinal, SemiFinal, Final };

struct PenaltyShootout { int goalsA, goalsB; };

struct MatchResult {                       // wynik meczu, temat wymaga struktury
    int         matchNumber;               // 1..51, numeracja UEFA
    Stage       stage;
    TeamId      teamA, teamB;
    int         goalsA, goalsB;            // po 90' albo po dogrywce, łącznie
    bool        extraTime = false;
    std::optional<PenaltyShootout> penalties;
    TeamId      winner() const;            // tylko dla fazy pucharowej
};

struct TeamState {                         // stan drużyny W JEDNYM przebiegu
    double currentElo;                     // zmienia się po meczach (dynamiczne ELO)
    double formOffset;                     // losowane raz na turniej ~ N(0, volatility)
};

struct MatchContext {
    const Team& a; const Team& b;
    const TeamState& stateA; const TeamState& stateB;
    Stage stage;
    bool  knockout;                        // czy potrzebny zwycięzca
};

class IMatchSimulator {
public:
    virtual ~IMatchSimulator() = default;
    virtual MatchResult play(const MatchContext&, int matchNumber, Rng&) const = 0;
};

class IRatingUpdater {
public:
    virtual ~IRatingUpdater() = default;
    /// Stan drużyny na początek przebiegu: ELO startowe + wylosowana forma.
    virtual TeamState initialState(const Team&, Rng&) const = 0;
    /// Aktualizacja po meczu (dynamiczne ELO; przy --static-elo nic nie robi).
    virtual void update(const MatchResult&, const Team& a, const Team& b,
                        TeamState& stateA, TeamState& stateB) const = 0;
};

class InputError : public std::runtime_error { /* plik, numer linii, opis */ };
```

Wiedza o formie i ELO należy do modelu (Osoba A). Dlatego turniej na początku każdego przebiegu tworzy `TeamState` przez `initialState()`, a Monte Carlo w ogóle nie zna `TeamState`.

**`Rng`**: własna klasa w `core`, oparta na `std::mt19937_64`, z **własnymi** implementacjami `uniform01()`, `bernoulli(p)`, `poisson(λ)` i `normal(μ, σ)`. Rozkłady z `<random>` (`std::poisson_distribution` i inne) są zaimplementowane inaczej w MSVC, a inaczej w libstdc++. Własne rozkłady usuwają główne źródło różnic między platformami.

**Gwarancja determinizmu:** ten sam seed i ta sama platforma dają identyczne wyniki **niezależnie od liczby wątków**. Sprawdza to test. Identyczność wyników między MSVC a GCC jest „best effort”, bo `std::exp`/`std::log` mogą się różnić na ostatnim bicie. Nie jest to twarde wymaganie i nie ma na nie testu w CI.

### 5.4 Interfejs turnieju (`tournament/` ↔ `montecarlo/`)

Wszystkie typy poniżej leżą w `core/`. Dzięki temu `montecarlo` nie zależy od `tournament`.

```cpp
struct FixedResults {                      // scenariusz „co jeśli”
    std::map<int, MatchResult> byMatchNumber;
};

struct TournamentOutcome {                 // wszystko, czego potrzebują statystyki
    std::array<std::array<TeamId,4>,6> groupStandings;   // [grupa][miejsce]
    std::array<TeamId,4>  qualifiedThirds;
    std::vector<MatchResult> matches;      // wszystkie 51 meczów
    Stage reached[24];                     // najdalsza faza każdej drużyny
    TeamId champion;
};

class ITournament {
public:
    virtual ~ITournament() = default;
    /// Sprawdza spójność scenariusza z regulaminem i drabinką; rzuca InputError.
    virtual void validate(const FixedResults&) const = 0;
    virtual TournamentOutcome run(const FixedResults&, Rng&) const = 0;
};
```

Implementacja `Euro24Tournament` dostaje w konstruktorze `const std::vector<Team>&`, `const IMatchSimulator&`, `const IRatingUpdater&` (oraz konfigurację: czy ELO ma być dynamiczne).

## 6. Działanie poszczególnych części

### 6.1 Wejście (`io/`, Osoba A)

`teams_euro2024.csv`:
```
code,name,group,position,elo,host,volatility,penalty_skill
GER,Germany,A,1,1988,1,40,0.1
SCO,Scotland,A,2,1782,0,40,0.0
...
```
- ELO z World Football Elo Ratings (eloratings.net) **na dzień przed turniejem (stan z 13.06.2024; mecz otwarcia był 14.06.2024)**. Dane uzupełnia Osoba A.
- `volatility` i `penalty_skill` to parametry eksperckie. Domyślnie wszystkie drużyny mają 40 i 0, a zespół może je zmienić z uzasadnieniem w `docs/`.
- Walidacja: dokładnie 24 drużyny, 6 grup po 4, w każdej grupie pozycje 1–4, unikalne kody. Każdy błąd ma czytelny komunikat z numerem linii.

`results_*.csv` (scenariusze „co jeśli”):
```
match,teamA,teamB,goalsA,goalsB,extra_time,pen_a,pen_b
1,GER,SCO,5,1,0,,
...
```
- Wiersz musi pasować do meczu o danym numerze. Dla fazy grupowej para drużyn musi się zgadzać z terminarzem (6.4). Dla fazy pucharowej patrz 6.5.

`model.ini`: proste `klucz=wartość` z parametrami z 6.2 i 6.3. Każdy parametr ma wartość domyślną w kodzie, a plik ją nadpisuje.

### 6.2 Model meczu (`model/`, Osoba A)

**Siła efektywna** drużyny w meczu:
`R = currentElo + formOffset + (isHost ? hostBonus : 0)`, domyślnie `hostBonus = 100`, tak jak w eloratings.net.

**Oczekiwane gole** przy różnicy `d = R_A − R_B`:
`λ_A = μ · exp(β · d / 400)`, `λ_B = μ · exp(−β · d / 400)`.
`μ` to średnia liczba goli drużyny w meczu Euro (ok. 1.3), a `β` to współczynnik kalibracji.

**Kalibracja (twarde kryterium akceptacji):** dla `d ∈ {0, 100, 200, 300, 400}` wartość `P(wygrana A) + 0.5·P(remis)` z symulacji 100 000 meczów ma się różnić o mniej niż 0.03 od oczekiwanego wyniku ELO `W_e = 1 / (10^(−d/400) + 1)`. Dobór `β` (i ewentualnie `μ`) to zadanie Osoby A, a wynik trafia do `model.ini` i testu.

**Model Poissona** (`PoissonMatchModel`, domyślny): gole A ~ Poisson(λ_A), gole B ~ Poisson(λ_B), losowane niezależnie.

**Model kwadransowy** (`QuarterHourMatchModel`, zgodny z tematem): 6 kwadransów. W każdym drużyna strzela gola z prawdopodobieństwem `p = 1 − exp(−λ/6)`, czyli najwyżej jednego gola na kwadrans. Ten model trzeba skalibrować osobno, bo ograniczenie do jednego gola na kwadrans zmienia rozkład wyników.

**Dogrywka** (oba modele): 2 × 15 minut z `λ/6` na kwadrans (w modelu Poissona: Poisson(λ/3) łącznie).

**Rzuty karne**: 5 serii, potem seria „nagłej śmierci” aż do rozstrzygnięcia. Skuteczność strzału wynosi `0.75 + 0.05 · penaltySkill` strzelającego minus `0.05 · penaltySkill` drużyny broniącej (bramkarza), obcięta do [0.5, 0.95]. Seria kończy się wcześniej, gdy jedna drużyna nie może już dogonić drugiej.

**Forma**: `formOffset ~ N(0, volatility)` jest losowany **raz na symulowany turniej** dla każdej drużyny. Oznacza to, że drużyna jest „w gazie” albo „bez formy” przez cały turniej. To realizuje wątek „różnej losowości formy” z tematu.

### 6.3 Dynamiczne ELO (`model/`, Osoba A)

`EloRatingUpdater` po każdym meczu aktualizuje `TeamState::currentElo` (tylko w danym przebiegu) według formuły World Football Elo:
- `ΔR = K · G · (W − W_e)`, gdzie `K = 50` dla finałów mistrzostw kontynentalnych, tak jak w eloratings.net (parametr).
- `G = 1` przy różnicy goli 0 lub 1, `1.5` przy 2, `1.75` przy 3, a przy N ≥ 4 `1.75 + (N−3)/8`.
- `W` = 1, 0.5 albo 0. Mecz rozstrzygnięty karnymi liczy się jako remis (`W = 0.5`), jak w eloratings.net.
- `W_e` liczone z siły efektywnej bez `formOffset`, ale z premią gospodarza.

Dynamiczne ELO można wyłączyć flagą `--static-elo`. Pozwala to pokazać na prezentacji, jak dynamika zmienia wyniki.

### 6.4 Faza grupowa (`tournament/`, Osoba B)

**Terminarz** jest generowany z pozycji w grupie według schematu UEFA 2024:
- kolejka 1: 1–2, 3–4;
- kolejka 2: 1–3, 2–4;
- kolejka 3: 4–1, 2–3.

Numery meczów 1–36 muszą odpowiadać oficjalnemu terminarzowi Euro 2024, bo pliki scenariuszy odwołują się do numerów. Mapowanie (grupa, kolejka, para) → numer meczu to stała tabela, przepisana z oficjalnego terminarza i pokryta testem.

**Tabela i tie-breakery** (regulamin UEFA EURO 2024, art. 18), przy równej liczbie punktów:
1. punkty w meczach bezpośrednich między zainteresowanymi drużynami;
2. różnica bramek w tych meczach;
3. bramki zdobyte w tych meczach;
4. jeśli po krokach 1–3 część drużyn nadal jest równa, kroki 1–3 stosuje się ponownie **tylko do tych drużyn** (rekurencyjnie);
5. różnica bramek we wszystkich meczach grupy;
6. bramki zdobyte we wszystkich meczach grupy;
7. *(regulaminowo: karne, gdy dwie równe drużyny grały ze sobą w ostatniej kolejce, a w grupie nie ma innych równych: **pomijamy**)*;
8. *(fair play: **pomijamy**)*;
9. zamiast rankingu eliminacji: **wyższe ELO przed turniejem**, a przy dalszej równości **kod drużyny alfabetycznie**.

Ostatni krok jest celowo **deterministyczny** (bez losowania). Dzięki temu w pełni ustalona grupa zawsze daje tę samą tabelę, a sprawdzanie scenariuszy (6.5) jest proste.

Kroki pominięte i zastąpione są opisane w `docs/` jako świadome uproszczenie. **Znany skutek:** w grupie C w 2024 r. Dania wyprzedziła Słowenię dopiero dzięki punktom fair play. U nas wyprzedza ją dzięki wyższemu ELO. Wynik się zgadza, ale z innego powodu, i trzeba to napisać w dokumentacji.

**Ranking trzecich miejsc**: punkty, różnica bramek, bramki zdobyte, zwycięstwa, potem ELO i kod drużyny (fair play pominięte). Awansują 4 najlepsze.

**Format zaszyty w jednym miejscu**: wszystkie stałe formatu (terminarz, drabinka, tabela trzecich miejsc) leżą w `tournament/euro24_format.{hpp,cpp}`. Gdyby przyszło dodać inny format („kierunek 3”), zmienia się tylko ten plik.

### 6.5 Faza pucharowa (`tournament/`, Osoba B)

Drabinka 1/8 Euro 2024 (numery meczów zgodne z UEFA):

| Mecz | Para |
|---|---|
| 37 | 1A – 2C |
| 38 | 2A – 2B |
| 39 | 1B – 3. z A/D/E/F |
| 40 | 1C – 3. z D/E/F |
| 41 | 1F – 3. z A/B/C |
| 42 | 2D – 2E |
| 43 | 1E – 3. z A/B/C/D |
| 44 | 1D – 2F |

Ćwierćfinały: 45: W39–W37, 46: W41–W42, 47: W43–W44, 48: W40–W38. Półfinały: W45–W46, W47–W48. Finał: W49–W50.

> **Zweryfikowane przez Osobę B (B1)** z oficjalnym terminarzem UEFA EURO 2024: pierwsza wersja tego dokumentu miała zamienione mecze 47 i 48. W 2024 r. mecz 47 to Holandia–Turcja (W43–W44), a mecz 48 to Anglia–Szwajcaria (W40–W38). Numeracja meczów grupowych idzie kolejkami (1–12, 13–24, 25–36), ale w obrębie kolejki nie jest ściśle chronologiczna.

**Przydział trzecich miejsc** (które 3. miejsce gra z 1B, 1C, 1E, 1F) zależy od tego, z których 4 grup pochodzą drużyny z trzecich miejsc. Jest to **tabela 15 kombinacji z załącznika regulaminu UEFA EURO 2024**. Osoba B przepisuje ją do stałej tablicy i pokrywa testem: przypadek z 2024 r. (awansowały 3. miejsca z grup C, D, E, F) musi dać 1B–3F, 1C–3E, 1E–3D, 1F–3C.

**Mecz pucharowy**: 90 minut. Przy remisie dogrywka, przy dalszym remisie rzuty karne. `MatchResult::winner()` jest zawsze określony.

**Wyniki ustalone w fazie pucharowej**: ustalony wynik meczu pucharowego wolno podać **tylko wtedy, gdy wszystkie mecze, od których zależy jego obsada, też są ustalone**. Graf zależności wynika z formatu:
- mecze 37, 38, 42, 44 zależą od meczów dwóch grup;
- mecze z udziałem 3. miejsc (39, 40, 41, 43) zależą od wszystkich 36 meczów grupowych;
- ćwierćfinał zależy od swoich dwóch meczów 1/8 (i tego, od czego one zależą), i tak dalej.

Sprawdza to `ITournament::validate()`. Wiedza o drabince zostaje w `tournament`, a `montecarlo` tylko woła tę metodę **przed** symulacją. Gdy zależności są ustalone, `validate()` wylicza obsadę meczu i porównuje ją z parą z pliku. Jest to możliwe, bo tie-breakery są deterministyczne. Przy niespójności program kończy się czytelnym błędem (`InputError`).

### 6.6 Monte Carlo (`montecarlo/`, Osoba C)

- `N` przebiegów dzieli się na **paczki** o stałym rozmiarze (np. 1000). Paczka `i` ma własny generator zainicjowany przez `SplitMix64(seed ⊕ i)`.
- Wątki (`std::jthread`, liczba z `--threads`, domyślnie `hardware_concurrency()`) pobierają numery paczek z `std::atomic<int>`. Każda paczka zapisuje wyniki do lokalnego `Stats`, a na końcu wszystkie `Stats` są sumowane. Sumowanie liczników jest przemienne, więc **wynik nie zależy od liczby wątków**. Pilnuje tego test.
- Przed startem: `ITournament::validate(fixed)`. W każdym przebiegu: `ITournament::run(fixed, rng)`. Turniej sam tworzy stan drużyn przez `IRatingUpdater::initialState()`.
- Wyjątek rzucony w wątku roboczym jest przechwytywany (`std::exception_ptr`) i ponownie rzucany w wątku głównym po zatrzymaniu pozostałych wątków.

**`Stats` (liczniki):**
- `reached[team][stage]`: ile razy drużyna doszła *co najmniej* do danej fazy (wyjście z grupy = dotarcie do 1/8);
- `groupPosition[team][1..4]`;
- `advancedAsThird[team]`;
- `finals[(teamX, teamY)]`, para nieuporządkowana (`std::map`);
- `r16Opponent[team][opponent]`.

**Prawdopodobieństwa** to licznik podzielony przez N. 95% przedział ufności: `p ± 1.96·√(p(1−p)/N)`.

### 6.7 Scenariusze i oś czasu (`montecarlo/`, Osoba C)

- **Scenariusz**: `--results plik.csv` wczytuje `FixedResults`. Ustalone mecze są przekazywane do każdego przebiegu, a turniej zamiast je symulować bierze gotowy wynik (i aktualizuje po nim dynamiczne ELO).
- **Oś czasu**: `--timeline` dla pliku z wynikami tworzy punkty kontrolne: przed turniejem, po 1., 2. i 3. kolejce, po 1/8, 1/4 i 1/2. Dla każdego punktu uruchamia osobne Monte Carlo z wynikami ustalonymi do tego momentu. Wynik to tabela „drużyna × punkt kontrolny → P(mistrzostwa)” oraz „→ P(wyjścia z grupy)”, zapisana do CSV.

### 6.8 Raport (`report/`, Osoba C)

- **Konsola**: tabela posortowana po P(mistrzostwa) z kolumnami: drużyna, grupa, ELO, P(1/8), P(1/4), P(1/2), P(finał), P(tytuł). Do tego tabele grup (macierze 4×4 miejsc), top 5 finałów i dla wybranej drużyny (`--team POL`) jej najczęstsi rywale w 1/8.
- **CSV**: `stages.csv`, `group_positions.csv`, `finals.csv`, `r16_opponents.csv`, `timeline.csv`.
- **JSON**: `report.json` ze wszystkim powyżej oraz metadanymi (seed, N, model, parametry, wersja).

### 6.9 CLI (`app/`, Osoba C)

```
eurosim --teams data/teams_euro2024.csv
        [--runs 100000] [--threads 8] [--seed 42]
        [--model poisson|quarter] [--config data/model.ini]
        [--results data/results_euro2024.csv] [--timeline]
        [--static-elo] [--team POL]
        [--out out/] [--single --verbose]   # jeden turniej z wypisanymi wszystkimi meczami
```

## 7. Podział pracy i kamienie milowe

| | Osoba A: dane i model | Osoba B: turniej | Osoba C: Monte Carlo, raport i CLI |
|---|---|---|---|
| **M0** (wspólnie, ~1 tydz.) | szkielet CMake, CI, `.clang-format`, CODEOWNERS; **wspólnie przeglądacie i zamrażacie `core/`** (typy, interfejsy, `Rng`); każdy dodaje do swojego modułu atrapę z jednym testem | ← | ← |
| **M1** (niezależnie) | parser CSV, `PoissonMatchModel`, karne, `EloRatingUpdater`, kalibracja | terminarz, tabela z tie-breakerami, 3. miejsca, drabinka, faza pucharowa. Testy na **atrapie modelu** (`ScriptedMatchSimulator` zwraca zadane wyniki) | runner wielowątkowy, `Stats`, raport w konsoli i CSV, CLI. Testy na **atrapie turnieju** (`FakeTournament`) |
| **M2** (integracja) | `QuarterHourMatchModel`, kalibracja drugiego modelu | test integracyjny na prawdziwych wynikach Euro 2024 | spięcie w `main`, tryb `--single --verbose` |
| **M3** | dane ELO dla 24 drużyn, uzasadnienie parametrów | wyniki ustalone w fazie pucharowej, walidacja spójności | scenariusze, oś czasu, JSON, analizy ścieżki |
| **M4** | wspólnie: dokumentacja, README, wykresy, prezentacja | ← | ← |

**Zasady współpracy:**
- Zmiana w `core/` wymaga PR z akceptacją **obu pozostałych osób**. Każda inna zmiana wymaga jednej akceptacji.
- Atrapy (`ScriptedMatchSimulator`, `FakeTournament`) są w `tests/support/` i każdy może z nich korzystać.
- CI (GitHub Actions): budowanie (Ubuntu z GCC, Windows z MSVC), `ctest`, sprawdzenie formatowania. PR nie przejdzie z czerwonym CI.

## 8. Testy (kryteria akceptacji)

**model/**
- Parser: poprawny plik → 24 drużyny; każdy rodzaj błędu → wyjątek z numerem linii.
- `Rng`: ten sam seed → ta sama sekwencja; średnia z `poisson(λ)` dla 10⁶ próbek ≈ λ (±1%).
- Kalibracja: kryterium z 6.2, dla obu modeli.
- Symetria: przy równym ELO P(wygrana A) ≈ P(wygrana B).
- Karne: zawsze kończą się zwycięzcą; przy `penaltySkill` równym 0 obie strony wygrywają ≈ 50%.
- ELO: 3–4 przypadki policzone ręcznie (np. 2:0, remis, wygrana po karnych liczona jako remis).

**tournament/**
- Tie-breakery: dwie drużyny równe (rozstrzyga mecz bezpośredni); trzy drużyny „w kółko” (każda wygrała raz); trzy równe, gdzie po krokach 1–3 dwie nadal są równe (rekurencja z kroku 4); pełny remis aż do ELO i kodu drużyny.
- **Grupa E 2024** (wszystkie cztery drużyny po 4 pkt): Rumunia jest przed Belgią dzięki bramkom w meczach bezpośrednich, mimo że Belgia wygrała z nią 2:0. Implementacja porównująca drużyny parami da tu zły wynik.
- **Grupa C 2024**: test przechodzi dzięki zastąpieniu fair play przez ELO (patrz 6.4). Komentarz w teście musi to mówić wprost.
- Trzecie miejsca: wszystkie 15 kombinacji ma przydział i każdy zwycięzca grupy dostaje rywala z dozwolonych grup.
- **Test integracyjny z prawdziwymi danymi**: wszystkie 51 prawdziwych wyników Euro 2024 jako `FixedResults` daje prawdziwe tabele grup, prawdziwe pary 1/8 i Hiszpanię jako mistrza.
- Faza pucharowa zawsze wyłania zwycięzcę.

**montecarlo/**
- **Determinizm**: ten sam seed przy `--threads 1` i `--threads 8` daje identyczne `Stats` (na tej samej platformie).
- Wyjątek w wątku roboczym trafia do wątku głównego i program nie zawiesza się.
- Spójność: suma P(tytuł) po drużynach = 1; dla każdej grupy suma P(miejsce k) = 1 dla każdego k; dokładnie 16 drużyn w 1/8 w każdym przebiegu.
- Scenariusz ze wszystkimi wynikami ustalonymi daje P(tytuł Hiszpanii) = 1.
- Niespójny scenariusz (ustalony ćwierćfinał bez ustalonych meczów 1/8) kończy się błędem walidacji.

**Wydajność (orientacyjnie)**: 100 000 przebiegów w czasie poniżej 10 s na 8 wątkach w trybie Release. Gdyby było wolniej, trzeba to zbadać, ale to nie blokuje projektu.

## 9. Co zostaje dla wykonawców

- Dokładny dobór `β` i `μ` dla obu modeli (kryterium jest w 6.2).
- Przepisanie tabeli 15 kombinacji i numeracji meczów z oficjalnych dokumentów UEFA oraz weryfikacja drabinki z 6.5.
- Wartości ELO, `volatility` i `penalty_skill` w danych.
- Wygląd tabel w konsoli i nazwy pól w JSON.
- Rozmiar paczki w Monte Carlo i ewentualne optymalizacje, przy zachowaniu determinizmu.
- Wewnętrzna struktura klas w module, byle zgodna z interfejsami z `core/`.

## 10. Cele dodatkowe (jeśli zostanie czas)

1. **Zmęczenie po dogrywce**: kara ELO w następnym meczu (parametr, domyślnie 0).
2. **Backtest**: dla 51 meczów Euro 2024 porównanie przewidywań modelu (W/R/P) z wynikami, miara Brier score. Porównanie modelu Poissona z kwadransowym i dynamicznego ELO ze statycznym.
3. `tools/plot_timeline.py`: wykres osi czasu z `timeline.csv` (matplotlib).
4. Wymyślony scenariusz Euro 2028 (gospodarze: Anglia, Szkocja, Walia, Irlandia, Irlandia Płn.) z wieloma gospodarzami.

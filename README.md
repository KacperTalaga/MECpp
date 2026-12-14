# EuroSim ⚽ — symulator mistrzostw Europy w C++20

[![CI](https://github.com/KacperTalaga/MECpp/actions/workflows/ci.yml/badge.svg)](https://github.com/KacperTalaga/MECpp/actions/workflows/ci.yml)

Projekt zaliczeniowy z C++, **temat nr 2: „Symulacja mistrzostw Europy w piłce nożnej”**, zespół trzyosobowy.

W skrócie: program bierze 24 drużyny z Euro 2024 (z ich rankingiem ELO), rozgrywa cały turniej mecz po meczu
(grupy → 1/8 → … → finał, z dogrywkami i karnymi), a potem robi to **100 000 razy** i liczy, kto ile razy
wyszedł z grupy, doszedł do finału i zgarnął puchar. **100 000 turniejów (5,1 mln meczów) liczy się w ok. 0,2 s** na 8 wątkach.

> **TL;DR dla prowadzącego** — trzy komendy i jesteśmy w domu:
> ```bash
> cmake --preset release && cmake --build --preset release
> build/release/app/eurosim --teams data/teams_euro2024.csv --runs 100000 --seed 1
> ctest --preset debug          # po: cmake --preset debug && cmake --build --preset debug
> ```
> Szczegóły niżej w [Jak to odpalić](#jak-to-odpalić).

---

## Spis treści

1. [Co to robi](#co-to-robi)
2. [Wyniki](#wyniki)
3. [Jak to odpalić](#jak-to-odpalić)
4. [Jak pracowaliśmy — najpierw analiza, potem kod](#jak-pracowaliśmy--najpierw-analiza-potem-kod)
5. [Architektura w pigułce](#architektura-w-pigułce)
6. [Model meczu i regulamin](#model-meczu-i-regulamin)
7. [Testy](#testy)
8. [Dane i źródła](#dane-i-źródła)
9. [Struktura repo](#struktura-repo)
10. [Zespół](#zespół)

---

## Co to robi

Wymagania z tematu (wszystkie zrobione):

- drużyny wczytywane z pliku CSV do `std::vector<Team>` + indeks `std::map<kod, TeamId>`,
- drużyna i wynik meczu jako struktury (`core::Team`, `core::MatchResult`),
- siła drużyn na podstawie **rankingu ELO**, symulujemy **liczbę goli**, a nie tylko W/R/P (0:0 jak najbardziej możliwe),
- pełny format Euro 2024: 6 grup, awans 2 pierwszych + 4 najlepszych z 3. miejsc, drabinka 1/8 → finał,
- Monte Carlo 100 000 razy → P(wyjścia z grupy), P(finału), P(mistrzostwa).

A że temat mówi „można symulację rozbudować w sposób bardziej zaawansowany”, to rozbudowaliśmy:

| Bajer | O co chodzi |
|---|---|
| 🎲 **Dwa modele meczu** | model kwadransowy z tematu (6 × 15 min, max 1 gol na kwadrans) oraz model Poissona. Oba skalibrowane pod ELO. |
| 🏠 **Przewaga gospodarza** | Niemcy dostają +100 ELO, tak jak na eloratings.net |
| 📈 **Forma** | każda drużyna losuje raz na turniej „formę” ~ N(0, σ) — raz jest w gazie, raz nie |
| 🔄 **Dynamiczne ELO** | po każdym meczu ranking drużyny się zmienia (wzór World Football Elo), więc rozpędzona drużyna jest groźniejsza w pucharach |
| 🤔 **Scenariusze „co jeśli”** | wczytujesz część wyników (prawdziwych albo wymyślonych), a program dosymulowuje resztę |
| ⏱️ **Oś czasu szans** | jak zmieniały się szanse drużyn: przed turniejem, po każdej kolejce, po 1/8, 1/4 i 1/2 |
| 🧭 **Analizy ścieżki** | najbardziej prawdopodobne finały, najczęstsi rywale danej drużyny w 1/8 |
| 📊 **Przedziały ufności** | każda liczba z 95% CI, żeby było widać, że 100 tys. przebiegów to dość |
| 🧵 **Wielowątkowość + determinizm** | ten sam `--seed` = **identyczny** wynik niezależnie od liczby wątków |
| 💾 **Raporty** | konsola, 5 plików CSV (pod wykresy) i pełny `report.json` |

---

## Wyniki

Wszystko poniżej da się odtworzyć 1:1, bo podajemy seed. Pełne wyniki tych przebiegów (konsola, CSV i `report.json`)
leżą w katalogu [`results/`](results/) — można je przejrzeć bez kompilowania czegokolwiek.

### Ile to trwa

Pomiar na AMD Ryzen 7 7800X3D (8 rdzeni), Windows 11, GCC 16, build Release, czas całego programu (z wczytaniem danych i raportami):

| Co | Ile symulacji | Czas |
|---|---|---:|
| Monte Carlo, 8 wątków | 100 000 turniejów = 5,1 mln meczów | **~0,22 s** |
| Monte Carlo, 1 wątek | 100 000 turniejów | ~1,15 s |
| Oś czasu (`--timeline`), 8 wątków | 7 punktów × 100 000 = 700 000 turniejów | ~1,3 s |

Założenie z analizy (NFR-03) było „100 000 przebiegów poniżej 10 s” — wyszło ok. 45 razy szybciej 🚀.
A wynik na 1 wątku i na 8 wątkach jest **bit w bit identyczny** (jest na to test).

### Kto miał wygrać Euro 2024? (przed turniejem)

`eurosim --teams data/teams_euro2024.csv --runs 100000 --seed 1`

```
TEAM GRP    ELO    R16     QF     SF  FINAL    WIN  95% CI
FRA  D     2076   94.8   76.3   51.2   33.0   20.0  [19.8, 20.3]
ESP  B     2020   93.4   67.6   40.3   22.7   12.2  [12.0, 12.4]
GER  A     1919   94.4   63.7   36.2   20.8   11.2  [11.1, 11.4]
POR  F     2002   96.9   62.4   37.4   19.5   10.1  [9.9, 10.3]
BEL  E     1988   97.2   61.5   30.0   16.2    8.3  [8.1, 8.5]
ENG  C     1980   92.6   61.1   33.6   16.3    8.1  [7.9, 8.3]
NED  D     1973   84.0   56.4   30.8   15.8    7.6  [7.4, 7.8]
...
POL  D     1745   27.3    9.7    3.0    0.9    0.2  [0.2, 0.3]
```

Faworytem była **Francja (20%)**, a prawdziwy mistrz — **Hiszpania** — był numerem 2 z 12%. Niemcy mimo
„tylko” 1919 ELO wskakują na 3. miejsce dzięki premii gospodarza. Polska… no cóż, 27% na wyjście z grupy
z Francją, Holandią i Austrią i 0,2% na mistrzostwo. Najbardziej prawdopodobny finał: **Francja – Portugalia (5,0%)**.
Najczęstszy rywal Polski w 1/8 (jeśli już wyjdzie): Ukraina (5,3%).

Pełny wydruk (z tabelami grup): [`results/przed-turniejem/konsola.txt`](results/przed-turniejem/konsola.txt).

### Co jest w `report.json`

To pełny „zrzut” wyników do dalszej obróbki (Python, Excel, wykresy). Dla każdej drużyny prawdopodobieństwa
każdej fazy i każdego miejsca w grupie, wszystkie pary finałowe (w tym przebiegu było ich 263) i rywale w 1/8.
Na górze metadane, żeby dało się wynik odtworzyć. Fragment z [`results/przed-turniejem/report.json`](results/przed-turniejem/report.json):

```json
{
  "metadata": { "seed": 1, "runs": 100000, "threads": 8, "model": "poisson", "dynamicElo": true, "version": "0.1.0" },
  "teams": [
    {
      "code": "GER", "name": "Germany", "group": "A", "elo": 1919.0,
      "stages": { "r16": 0.94397, "qf": 0.63651, "sf": 0.36228, "final": 0.2084, "champion": 0.11246 },
      "groupPositions": [0.6374, 0.22725, 0.09673, 0.03862],
      "advancedAsThird": 0.07932
    }
  ],
  "finals": [ { "teamA": "FRA", "teamB": "POR", "probability": 0.04964 } ],
  "roundOf16Opponents": { "POL": [ { "opponent": "UKR", "probability": 0.05349 } ] }
}
```
(fragment skrócony — w pliku są wszystkie 24 drużyny i komplet par)

### Oś czasu na prawdziwych wynikach Euro 2024

`eurosim --teams data/teams_euro2024.csv --results data/results_euro2024.csv --timeline --runs 100000 --seed 1 --out out/`

P(mistrzostwa) w % w kolejnych punktach turnieju (z [`results/os-czasu-euro2024/timeline.csv`](results/os-czasu-euro2024/timeline.csv)):

| Drużyna | start | po 1. kolejce | po 2. | po 3. | po 1/8 | po 1/4 | po 1/2 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 🇪🇸 Hiszpania | 12.2 | 16.5 | 18.3 | 22.3 | 22.1 | 38.4 | **69.5** |
| 🏴 Anglia | 8.1 | 9.3 | 8.4 | 10.6 | 12.6 | 15.4 | 30.5 |
| 🇫🇷 Francja | 20.0 | 22.8 | 21.5 | 16.0 | 22.8 | 27.8 | 0.0 |
| 🇩🇪 Niemcy | 11.2 | 12.6 | 13.4 | 13.6 | 16.1 | 0.0 | 0.0 |
| 🇳🇱 Holandia | 7.6 | 8.7 | 8.8 | 10.2 | 13.6 | 18.4 | 0.0 |
| 🇵🇹 Portugalia | 10.1 | 10.2 | 11.9 | 6.8 | 5.8 | 0.0 | 0.0 |
| 🇵🇱 Polska | 0.2 | 0.1 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 |

W tym samym katalogu jest też `konsola.txt` i `report.json` dla stanu po wszystkich 51 meczach.

Fajnie widać, jak Hiszpania wygrywając wszystko w grupie (i podbijając sobie dynamiczne ELO) wyprzedza Francję
już po fazie grupowej, a przed finałem z Anglią ma prawie 70%. Gdy wrzucimy **wszystkie 51** wyników, program
zgodnie z rzeczywistością daje Hiszpanii 100,0% — to jest też jeden z testów.

### Porównanie ustawień (P(mistrzostwa), seed 1, 100k)

| Drużyna | Poisson + dynamiczne ELO (domyślnie) | `--model quarter` | `--static-elo` |
|---|---:|---:|---:|
| FRA | 20.0 | 20.3 | 22.9 |
| ESP | 12.2 | 12.3 | 13.2 |
| GER | 11.2 | 11.3 | 11.8 |
| POR | 10.1 | 9.9 | 10.1 |

Wnioski:
- model kwadransowy i Poisson dają prawie to samo — czyli kalibracja obu modeli pod ELO zadziałała,
- przy statycznym ELO faworyci są jeszcze mocniejsi; dynamiczne ELO daje słabszym szansę się „rozpędzić”.

### Pojedynczy turniej

`eurosim --teams data/teams_euro2024.csv --single --seed 7` wypisuje wszystkie 51 meczów. W tym seedzie
Polska wygrywa grupę D przed Francją 🙂, a Niemcy biorą puchar po 0:0 i karnych z Belgią w finale.

---

## Jak to odpalić

### Wymagania

- **CMake ≥ 3.21**
- kompilator **C++20 ze wsparciem `std::format`**: GCC ≥ 13, MSVC 2022 (Visual Studio 17), Clang ≥ 17
- **internet przy pierwszej konfiguracji** — CMake sam pobiera (FetchContent) Catch2 v3, CLI11 i nlohmann/json.
  Nic nie trzeba instalować ręcznie.

Testowane: Windows 11 + MinGW-w64 GCC 16 + Ninja (lokalnie), oraz w CI na GitHub Actions: Ubuntu (GCC) i Windows (MSVC).

### Budowanie

```bash
git clone https://github.com/KacperTalaga/MECpp.git
cd MECpp

cmake --preset release            # konfiguracja (Release, do odpalania i pomiarów)
cmake --build --preset release    # kompilacja
```

Program ląduje w `build/release/app/eurosim` (`eurosim.exe` na Windows).
Uwaga: przy generatorze Visual Studio (multi-config) będzie to `build/release/app/Release/eurosim.exe`.

Dostępne presety: `debug` (z testami), `release`, `ci` (Debug + ostrzeżenia traktowane jak błędy, to samo co w CI).

### Przykłady

Poniżej `eurosim` = ścieżka do zbudowanego programu, np. `build/release/app/eurosim`
(w PowerShellu: `.\build\release\app\eurosim.exe`). Komendy odpalamy z głównego katalogu repo.

```bash
# 1. Podstawa: 100 000 turniejów, tabela szans + najczęstsze finały
eurosim --teams data/teams_euro2024.csv --runs 100000 --seed 1

# 2. To samo z tabelami grup i rywalami Polski w 1/8, raporty do plików
eurosim --teams data/teams_euro2024.csv --seed 1 --verbose --team POL --out out/

# 3. Jeden turniej, mecz po meczu
eurosim --teams data/teams_euro2024.csv --single --seed 7

# 4. Oś czasu na prawdziwych wynikach (timeline.csv w out/)
eurosim --teams data/teams_euro2024.csv --results data/results_euro2024.csv --timeline --out out/

# 5. "Co jeśli": znamy tylko fazę grupową (nagłówek + mecze 1–36), resztę symulujemy
mkdir -p out
head -n 37 data/results_euro2024.csv > out/after_groups.csv
eurosim --teams data/teams_euro2024.csv --results out/after_groups.csv --seed 1

# 6. Inny model / bez dynamicznego ELO / własne parametry
eurosim --teams data/teams_euro2024.csv --model quarter
eurosim --teams data/teams_euro2024.csv --static-elo
eurosim --teams data/teams_euro2024.csv --config data/model.ini
```

Na Windows w PowerShellu przykład 5 to: `mkdir out -Force; Get-Content data/results_euro2024.csv -TotalCount 37 | Set-Content out/after_groups.csv`.

Własny scenariusz „co jeśli” to po prostu CSV w tym samym formacie co `data/results_euro2024.csv` — możesz wpisać
np. że Polska wygrała z Francją 3:0 i zobaczyć, co się stanie. Program sprawdza, czy scenariusz ma sens
(np. nie da się ustalić wyniku ćwierćfinału, jeśli nie są ustalone mecze, od których zależy, kto w nim gra).

### Wszystkie opcje

| Opcja | Domyślnie | Co robi |
|---|---|---|
| `--teams PLIK` | — (wymagane) | CSV z drużynami |
| `--runs N` | 100000 | ile turniejów zasymulować |
| `--threads N` | 0 = wszystkie rdzenie | liczba wątków (nie wpływa na wynik!) |
| `--seed N` | losowy (wypisywany) | ziarno generatora — ten sam seed = ten sam wynik |
| `--model poisson\|quarter` | poisson | model meczu |
| `--config PLIK` | — | parametry modelu (`data/model.ini`) |
| `--results PLIK` | — | ustalone wyniki („co jeśli”) |
| `--timeline` | wył. | oś czasu szans (zapis do `timeline.csv`, wymaga `--out`) |
| `--static-elo` | wył. | wyłącza dynamiczne ELO |
| `--team KOD` | — | najczęstsi rywale tej drużyny w 1/8 (np. `POL`) |
| `--out KATALOG` | — | zapis CSV + JSON (katalog tworzy się sam) |
| `--single` | wył. | jeden turniej, wszystkie mecze |
| `--verbose` | wył. | dodatkowo tabele grup (macierz miejsc 4×4) |

Kody wyjścia: `0` OK, `2` błąd w danych (z nazwą pliku i numerem linii), inny niezerowy — złe argumenty.

### Pliki wyjściowe (`--out`)

| Plik | Zawartość |
|---|---|
| `stages.csv` | P(1/8, 1/4, 1/2, finał, tytuł) dla każdej drużyny |
| `group_positions.csv` | P(1., 2., 3., 4. miejsca w grupie) i P(awansu z 3. miejsca) |
| `finals.csv` | wszystkie pary finałowe z prawdopodobieństwem |
| `r16_opponents.csv` | rywale w 1/8 dla każdej drużyny |
| `timeline.csv` | oś czasu (tylko z `--timeline`) |
| `report.json` | wszystko powyżej + metadane (seed, liczba przebiegów, model, wersja) |

Liczby zawsze z kropką dziesiętną — nawet na Windowsie z polskimi ustawieniami regionalnymi (dla CSV sprawdza to test 😉).

---

## Jak pracowaliśmy — najpierw analiza, potem kod

Postanowiliśmy podejść do projektu **jak w normalnej firmie IT**, a nie „siadamy i klepiemy `main.cpp`”.
Najpierw był **ogrom analizy**, a dopiero potem kodowanie. Pierwszy commit z kodem pojawił się dopiero wtedy,
gdy mieliśmy rozpisane wymagania, architekturę, interfejsy i plan pracy dla każdej osoby.
Sama dokumentacja w `docs/` to ponad **3 400 linii** — więcej niż niejeden projekt ma kodu 😅.

Co powstało przed kodem:

1. **Dokument projektowy** — [`docs/2026-12-08-euro-sim-design.md`](docs/2026-12-08-euro-sim-design.md):
   cele, nie-cele i **anty-cele** (np. „gruby `main.cpp`”, „wyniki zależne od liczby wątków”),
   rozważane podejścia, priorytety MUST/SHOULD/COULD, model matematyczny, regulamin, kryteria akceptacji.
2. **Dokumentacja analityczna** — [`docs/analysis/`](docs/analysis/README.md):
   słownik pojęć, aktorzy i przypadki użycia (UC1–UC6), wymagania funkcjonalne FR-01…FR-20 i niefunkcjonalne
   NFR-01…NFR-05 z przypisaniem do modułów i testów, diagramy w Mermaid: modułów, klas, sekwencji, przepływu danych,
   format turnieju. Wszystkie diagramy na jednej stronie: `python tools/render_diagrams.py` → `docs/analysis/diagrams.html`.
3. **Plany implementacji dla każdej osoby** — [`docs/plans/`](docs/plans/README.md): zadania z dokładnymi
   sygnaturami, testami do napisania i komendami. Osobny plan „M0” na wspólny fundament.
4. **Kontrakt między osobami** — moduł `core/` (typy + interfejsy) ustaliliśmy i „zamroziliśmy” razem na początku.
   Każdy dostał też **atrapy** (`ScriptedMatchSimulator`, `FakeTournament`), więc mógł pisać i testować swój moduł,
   zanim reszta skończyła swoje. Dzięki temu trzy osoby pracowały **równolegle** i nikt na nikogo nie czekał.

A potem już proces jak w firmie:

- **GitHub Flow**: chroniony `main`, każda funkcjonalność na gałęzi `feature/…`, **Pull Request + code review**,
- **CI na GitHub Actions**: build na Ubuntu (GCC) i Windows (MSVC), wszystkie testy, sprawdzenie formatowania;
  czerwone CI = nie da się zmergować,
- **TDD** dla logiki (tie-breakery, drabinka, ELO, parsery, statystyki): najpierw test, potem kod,
- **Conventional Commits** (`feat(tournament): …`, `fix(model): …`), szablon PR-a,
- wspólne zasady stylu w [`AGENTS.md`](AGENTS.md) (dla ludzi i narzędzi AI) + `.clang-format`,
  ostrzeżenia `-Wall -Wextra -Wpedantic` / `/W4` traktowane w CI jak błędy.

Efekt: integracja trzech modułów pisanych osobno sprowadziła się do jednego pliku `app/app.cpp`, który
skleja gotowe klocki — bez poprawiania ani jednej linijki w modułach kolegów.

---

## Architektura w pigułce

```
app (CLI: eurosim)  ──►  montecarlo  ──►  report
  │                         │
  │                         └─► core::ITournament (interfejs)
  ├─► tournament ──► core::IMatchSimulator, core::IRatingUpdater (interfejsy)
  ├─► model ──► core
  └─► io ──► core
core: typy, interfejsy, Rng — zależy tylko od biblioteki standardowej
```

| Moduł | Co robi | Kto |
|---|---|---|
| `core/` | wspólne typy (`Team`, `MatchResult`…), interfejsy, generator `Rng` | Osoba C (kontrakt uzgodniony przez wszystkich) |
| `io/` | wczytywanie drużyn, wyników i `model.ini` z walidacją | Osoba A |
| `model/` | model Poissona, model kwadransowy, karne, dynamiczne ELO | Osoba A |
| `tournament/` | terminarz, tabele z tie-breakerami UEFA, 3. miejsca, drabinka | Osoba B |
| `montecarlo/` | wielowątkowy runner, statystyki, oś czasu | Osoba C |
| `report/` | konsola, CSV, JSON | Osoba C |
| `app/` | CLI, sklejenie wszystkiego | Osoba C |

Zależności idą **tylko w dół**: turniej nie wie, jaki jest model meczu (zna tylko interfejs), a Monte Carlo
nie wie nic o regulaminie Euro. Każdy moduł to osobny target CMake.

Kilka rzeczy, z których jesteśmy dumni:
- **Determinizm**: praca jest dzielona na paczki po 1000 turniejów, a każda paczka ma własne ziarno wyliczone z
  `seed` i numeru paczki. Wątki mogą brać paczki w dowolnej kolejności, a wynik i tak jest identyczny.
- **Własne rozkłady losowe** w `core::Rng` (Poisson, normalny…), bo `std::poisson_distribution` daje inne liczby
  na MSVC i na GCC.
- Obiekty współdzielone przez wątki (model, turniej) są bezstanowe — zero mutexów w gorącej pętli.

---

## Model meczu i regulamin

**Siła w meczu** = ELO + forma + (gospodarz ? 100 : 0).
**Oczekiwane gole** przy różnicy sił `d`: `λ = μ · exp(±β · d / 400)`, `μ = 1.3`.

- **Poisson**: gole ~ Poisson(λ) dla każdej drużyny.
- **Kwadransowy** (pomysł z tematu): 6 kwadransów, w każdym gol z prawdopodobieństwem `1 − exp(−λ/6)`.
- **Dogrywka**: jeszcze 2 kwadranse; **karne**: 5 serii + „nagła śmierć”.
- **Kalibracja**: dobraliśmy `β` tak, żeby `P(wygrana) + ½·P(remis)` zgadzało się z oczekiwanym wynikiem ELO
  `1 / (10^(−d/400) + 1)` z dokładnością ~0,01 dla d = 0…400 (test: 100 000 meczów na każdą różnicę ELO). Parametry: [`data/model.ini`](data/model.ini).
- **Dynamiczne ELO**: `ΔR = K · G · (W − W_e)`, K = 50, G zależy od różnicy bramek — jak na eloratings.net.

**Regulamin** (UEFA EURO 2024, art. 18): tie-breakery z meczami bezpośrednimi (rekurencyjnie, czyli
grupa E 2024, gdzie wszyscy mieli po 4 pkt, wychodzi poprawnie), ranking trzecich miejsc i oficjalna tabela
15 kombinacji przydziału trzecich miejsc do drabinki.

Świadome uproszczenia (opisane w [`docs/analysis/tournament-format.md`](docs/analysis/tournament-format.md)):
- **fair play** (kartki) pomijamy — zamiast tego rozstrzyga wyższe ELO przed turniejem. Skutek: w grupie C 2024
  Dania i tak jest przed Słowenią, tylko z innego powodu niż w rzeczywistości,
- karne przy remisie dwóch drużyn w ostatniej kolejce — pomijamy.

Mimo to **cały prawdziwy turniej Euro 2024 odtwarza się 1:1** — tabele grup, trzecie miejsca (kombinacja CDEF),
pary 1/8 i mistrz Hiszpania. Pilnuje tego test integracyjny.

---

## Testy

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug                 # wszystkie (139 testów, ~2–3 s)
ctest --preset debug -R tournament   # tylko jeden moduł
```

Catch2 v3, każdy moduł testowany osobno na atrapach + testy integracyjne na prawdziwych danych. Kilka ciekawszych:

- **kalibracja** obu modeli meczu pod ELO (100 tys. meczów na każdą różnicę ELO, stały seed),
- **tie-breakery**: dwie i trzy drużyny „w kółko”, rekurencja, prawdziwe grupy C i E z 2024,
- wszystkie **15 kombinacji** trzecich miejsc,
- **„Real EURO 2024 results reproduce the real tournament”** — 51 prawdziwych wyników → prawdziwe tabele i mistrz,
- **determinizm**: ten sam seed na 1 i na 8 wątkach → identyczne statystyki,
- wyjątek w wątku roboczym nie zawiesza programu,
- polskie locale nie psuje kropek w CSV,
- testy całego programu: ten sam seed → identyczny wydruk, brak pliku → kod 2, Hiszpania 100% przy pełnych wynikach.

---

## Dane i źródła

- [`data/teams_euro2024.csv`](data/teams_euro2024.csv) — 24 drużyny, grupy z losowania UEFA, ELO z
  [World Football Elo Ratings](https://www.eloratings.net/) na dzień przed turniejem (13.06.2024).
- [`data/results_euro2024.csv`](data/results_euro2024.csv) — wszystkie 51 prawdziwych wyników (14.06–14.07.2024)
  z dogrywkami i karnymi.
- [`data/model.ini`](data/model.ini) — parametry modelu z komentarzami.
- Regulamin UEFA EURO 2024 (terminarz, drabinka, tabela trzecich miejsc).

Dokładne źródła i sposób wyliczenia liczb: [`data/README.md`](data/README.md).

---

## Struktura repo

```
├── app/                 # CLI eurosim (main.cpp, cli.cpp, app.cpp)
├── src/
│   ├── core/            # typy, interfejsy, Rng
│   ├── io/              # wczytywanie danych
│   ├── model/           # modele meczu, karne, ELO
│   ├── tournament/      # regulamin, grupy, drabinka
│   ├── montecarlo/      # runner, statystyki, oś czasu
│   └── report/          # konsola, CSV, JSON
├── tests/               # testy Catch2 per moduł + atrapy w tests/support/
├── data/                # drużyny, prawdziwe wyniki, parametry modelu
├── results/             # gotowe wyniki przykładowych przebiegów (konsola, CSV, report.json)
├── docs/                # dokument projektowy, analiza, plany
├── tools/               # render_diagrams.py
├── cmake/               # zależności i ostrzeżenia
└── .github/             # CI + szablon PR
```

---

## Zespół

| Osoba | Zakres |
|---|---|
| **Osoba A** — Franek Sarapata | dane (`io/`), modele meczu, karne, ELO (`model/`), ranking ELO drużyn |
| **Osoba B** — Miłosz Bielenia | regulamin i turniej (`tournament/`), prawdziwe wyniki Euro 2024 |
| **Osoba C** — Kacper Talaga | wspólny fundament (`core/`, CMake, CI), Monte Carlo (`montecarlo/`), raporty (`report/`), CLI i spięcie całości (`app/`) |
| wszyscy | analiza, dokumentacja, code review |

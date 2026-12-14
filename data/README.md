# Dane wejściowe EuroSim

## `teams_euro2024.csv` — drużyny Euro 2024

Kolejność i pozycje w grupach (A1…F4) według losowania UEFA EURO 2024.

**Jak wyliczono `elo`:** tabela turnieju na eloratings.net (zakładka „Final Ratings”, stan z 14.07.2024) podaje ranking po turnieju (`Rating`) i jego zmianę w trakcie turnieju (`Change → Rating`). Ranking startowy = `Rating − Change`. Zmiany wszystkich 24 drużyn sumują się do 0, co potwierdza, że obejmują wyłącznie mecze Euro 2024. Do sprawdzenia: zakładka „Starting Ratings” na tej samej stronie powinna dać te same liczby.

Format: `code,name,group,position,elo,host,volatility,penalty_skill` (nagłówek dokładnie taki).

| Kolumna | Znaczenie |
|---|---|
| `code` | trzyliterowy kod drużyny (np. `POL`), unikalny |
| `name` | nazwa wyświetlana (bez przecinków) |
| `group` | grupa `A`–`F` |
| `position` | pozycja z losowania w grupie, 1–4 (A1, A2, …) |
| `elo` | ranking World Football Elo przed turniejem |
| `host` | `1` dla gospodarza (GER), inaczej `0` |
| `volatility` | odchylenie standardowe formy w punktach ELO (losowane raz na turniej) |
| `penalty_skill` | umiejętność w rzutach karnych, −1..1 (0 = przeciętna) |

- **Źródło ELO:** World Football Elo Ratings, <https://www.eloratings.net/>, stan z **13.06.2024** (dzień przed meczem otwarcia 14.06.2024).
- **`volatility = 40`, `penalty_skill = 0`** dla wszystkich drużyn: brak wiarygodnych danych, które uzasadniałyby różnicowanie. 40 punktów ELO to mniej więcej typowa zmiana rankingu drużyny w trakcie jednego turnieju. Zmiana tych wartości wymaga uzasadnienia w tym pliku.

## `results_euro2024.csv` — prawdziwe wyniki Euro 2024

Wszystkie 51 meczów UEFA EURO 2024 (14.06–14.07.2024). Używane w teście integracyjnym (`tests/tournament/real_euro2024_test.cpp`) i jako scenariusz „co jeśli” (`--results`).

Format: `match,teamA,teamB,goalsA,goalsB,extra_time,pen_a,pen_b` (nagłówek dokładnie taki).

| Kolumna | Znaczenie |
|---|---|
| `match` | numer meczu UEFA, 1–51 (zgodny z oficjalnym terminarzem, patrz `tournament/euro24_format.cpp`) |
| `teamA`, `teamB` | kody drużyn w kolejności z oficjalnego terminarza |
| `goalsA`, `goalsB` | gole po 90 minutach albo, gdy była dogrywka, łącznie z dogrywką (bez karnych) |
| `extra_time` | `1`, gdy mecz miał dogrywkę, inaczej `0` |
| `pen_a`, `pen_b` | wynik serii rzutów karnych; puste, gdy jej nie było |

- **Źródło wyników:** UEFA, „UEFA EURO 2024 results: When and where were the matches?”, <https://www.uefa.com/uefaeuro/history/news/0275-151eb1c333ea-d30deec67b13-1000--euro-2024-results-when-and-where-were-the-matches/> (odczyt 14.12.2026).
- **Numery meczów i kolejność drużyn:** oficjalny terminarz UEFA EURO 2024 (źródło w komentarzu w `src/tournament/euro24_format.cpp`).
- **Kontrola:** test integracyjny sprawdza, że z tych wyników wychodzą prawdziwe tabele wszystkich 6 grup (zgodne z Wikipedią, „UEFA Euro 2024”), klucz trzecich miejsc `CDEF`, wszystkie pary fazy pucharowej i Hiszpania jako mistrz.
- Mecze z dogrywką: 40 ENG–SVK 2:1, 45 ESP–GER 2:1, 41 POR–SVN 0:0 (k. 3:0), 46 POR–FRA 0:0 (k. 3:5), 48 ENG–SUI 1:1 (k. 5:3).

## `model.ini` — parametry modelu

Opis kluczy i kalibracji w komentarzach w pliku. Wartości domyślne są też wpisane w kod (`model::ModelParams`), więc plik jest opcjonalny.

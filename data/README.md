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

## `model.ini` — parametry modelu

Opis kluczy i kalibracji w komentarzach w pliku. Wartości domyślne są też wpisane w kod (`model::ModelParams`), więc plik jest opcjonalny.

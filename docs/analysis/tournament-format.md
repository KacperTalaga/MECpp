# Format turnieju — UEFA EURO 2024

Powiązane: [README](README.md) · [flows.md](flows.md) · [architecture.md](architecture.md)

> Źródło prawdy: oficjalny regulamin i terminarz UEFA EURO 2024. Wartości poniżej służą do zrozumienia struktury.
> Przed użyciem w kodzie (`tournament/euro24_format.cpp`) każdą tabelę **trzeba sprawdzić** z dokumentami UEFA i podać źródło w komentarzu.

## 1. Fazy turnieju

```mermaid
flowchart LR
    g["Faza grupowa<br/>6 grup × 4 drużyny<br/>36 meczów (1–36)"] --> q["Awans: 12 drużyn z miejsc 1–2<br/>+ 4 najlepsze z 3. miejsc<br/>= 16 drużyn"]
    q --> r16["1/8 finału<br/>8 meczów (37–44)"]
    r16 --> qf["1/4 finału<br/>4 mecze (45–48)"]
    qf --> sf["1/2 finału<br/>2 mecze (49–50)"]
    sf --> f["Finał<br/>mecz 51"]
```

Łącznie **51 meczów** na jeden przebieg. Nie ma meczu o 3. miejsce.

## 2. Grupy (losowanie z 2.12.2023, pozycje w grupie)

| Poz. | A | B | C | D | E | F |
|---|---|---|---|---|---|---|
| 1 | Niemcy (gosp.) | Hiszpania | Słowenia | Polska | Belgia | Turcja |
| 2 | Szkocja | Chorwacja | Dania | Holandia | Słowacja | Gruzja |
| 3 | Węgry | Włochy | Serbia | Austria | Rumunia | Portugalia |
| 4 | Szwajcaria | Albania | Anglia | Francja | Ukraina | Czechy |

## 3. Terminarz w grupie (wzór kolejek)

```mermaid
flowchart LR
    subgraph K1["Kolejka 1"]
        m1["1 – 2"]
        m2["3 – 4"]
    end
    subgraph K2["Kolejka 2"]
        m3["1 – 3"]
        m4["2 – 4"]
    end
    subgraph K3["Kolejka 3 (równocześnie)"]
        m5["4 – 1"]
        m6["2 – 3"]
    end
    K1 --> K2 --> K3
```

Numery meczów 1–36 (kolejność dni i grup) — stała tabela w `euro24_format.cpp`, przepisana z oficjalnego terminarza.
Numeracja idzie kolejkami (1–12, 13–24, 25–36), ale w obrębie kolejki **nie jest ściśle chronologiczna** (np. mecz 5 to SRB–ENG, mecz 7 to POL–NED, choć POL–NED grano wcześniej). Oś czasu korzysta tylko z granic kolejek, więc to jej nie dotyczy.

## 4. Trzecie miejsca

Z 6 drużyn z 3. miejsc awansują 4 najlepsze. Grają z czterema zwycięzcami grup: **1B, 1C, 1E, 1F**.
Z kim dokładnie — zależy od tego, **z których 4 grup** są awansujące 3. miejsca: C(6,4) = **15 kombinacji**, każda ma przypisany układ w regulaminie.

| Zwycięzca grupy | Może trafić na 3. miejsce z grup |
|---|---|
| 1B | A, D, E, F |
| 1C | D, E, F |
| 1E | A, B, C, D |
| 1F | A, B, C |

```mermaid
flowchart LR
    t["6 drużyn z 3. miejsc"] --> rank["ranking:<br/>pkt → różnica bramek → bramki →<br/>zwycięstwa → ELO → kod"]
    rank --> top4["4 najlepsze<br/>np. z grup C, D, E, F"]
    top4 --> key["klucz kombinacji: 'CDEF'"]
    key --> lut[["tabela 15 kombinacji<br/>(stała w kodzie)"]]
    lut --> assign["1B–3F · 1C–3E · 1E–3D · 1F–3C<br/>(przypadek z 2024 r. — test)"]
```

## 5. Drabinka fazy pucharowej

```mermaid
flowchart LR
    m37["37: 1A – 2C"] --> m45
    m39["39: 1B – 3A/D/E/F"] --> m45
    m41["41: 1F – 3A/B/C"] --> m46
    m42["42: 2D – 2E"] --> m46
    m43["43: 1E – 3A/B/C/D"] --> m47
    m44["44: 1D – 2F"] --> m47
    m38["38: 2A – 2B"] --> m48
    m40["40: 1C – 3D/E/F"] --> m48

    m45["45: QF<br/>W39 – W37"] --> m49
    m46["46: QF<br/>W41 – W42"] --> m49
    m47["47: QF<br/>W43 – W44"] --> m50
    m48["48: QF<br/>W40 – W38"] --> m50

    m49["49: SF<br/>W45 – W46"] --> m51
    m50["50: SF<br/>W47 – W48"] --> m51

    m51(["51: FINAŁ<br/>W49 – W50"])
```

**Kontrola z rzeczywistością (2024):** ćwierćfinały Hiszpania–Niemcy (45), Portugalia–Francja (46), Holandia–Turcja (47),
Anglia–Szwajcaria (48); półfinały Hiszpania–Francja, Anglia–Holandia; finał Hiszpania–Anglia 2:1.

## 6. Zależności obsady meczów (do walidacji scenariuszy)

```mermaid
flowchart BT
    gA["grupa A"] --> m37 & m38
    gB["grupa B"] --> m38
    gC["grupa C"] --> m37
    gD["grupa D"] --> m42 & m44
    gE["grupa E"] --> m42
    gF["grupa F"] --> m44
    all["WSZYSTKIE grupy<br/>(ranking 3. miejsc)"] --> m39 & m40 & m41 & m43

    m37["37"] --> m45["45"]
    m39["39"] --> m45
    m41["41"] --> m46["46"]
    m42["42"] --> m46
    m43["43"] --> m47["47"]
    m44["44"] --> m47
    m38["38"] --> m48["48"]
    m40["40"] --> m48
    m45 --> m49["49"]
    m46 --> m49
    m47 --> m50["50"]
    m48 --> m50
    m49 --> m51["51"]
    m50 --> m51
```

Ustalony wynik meczu `k` jest dozwolony tylko, gdy ustalone są **wszystkie** mecze leżące poniżej `k` w tym grafie.

## 7. Tie-breakery w grupie — jak są zaimplementowane

Kod: `tournament/standings.cpp` (`rankGroup`). Przy równej liczbie punktów (regulamin UEFA EURO 2024, art. 18):

1. (a)–(c) punkty, różnica bramek i bramki zdobyte **w meczach między zainteresowanymi drużynami** (mini-tabela całej grupy remisujących, nie porównania parami);
2. (d) jeśli część drużyn nadal jest równa — kroki (a)–(c) **ponownie, tylko dla nich** (rekurencja);
3. (e)–(f) różnica bramek i bramki zdobyte we wszystkich meczach grupy;
4. (g) karne między dwiema drużynami w ostatniej kolejce — **pomijamy**;
5. (h) fair play — **pomijamy**;
6. (i) ranking eliminacji zastępujemy **wyższym ELO przed turniejem**, potem **kodem drużyny alfabetycznie**.

Brak losowania: w pełni ustalona grupa zawsze daje tę samą tabelę, dzięki czemu `validate()` może wyliczyć obsadę 1/8.

**Znany skutek uproszczenia:** w grupie C w 2024 r. Dania wyprzedziła Słowenię dzięki punktom fair play. U nas wyprzedza ją dzięki wyższemu ELO — wynik ten sam, powód inny (test „EURO 2024 group C” mówi to wprost).

Ranking trzecich miejsc (`third_place.cpp`): punkty → różnica bramek → bramki → zwycięstwa → ELO → kod (fair play pominięte).

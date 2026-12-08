# Przepływy i algorytmy — EuroSim

Powiązane: [README](README.md) · [architecture.md](architecture.md) · [tournament-format.md](tournament-format.md)

## 1. Monte Carlo — sekwencja wywołań

```mermaid
sequenceDiagram
    autonumber
    actor U as Użytkownik
    participant App as app (main)
    participant IO as io
    participant R as montecarlo::Runner
    participant W as wątek roboczy (×T)
    participant T as ITournament (Euro24Tournament)
    participant M as IMatchSimulator
    participant E as IRatingUpdater
    participant Rep as report

    U->>App: eurosim --teams … --runs N --threads T --seed S
    App->>IO: readTeams(), readResults(), readConfig()
    IO-->>App: vector<Team>, FixedResults, ModelParams
    App->>App: utwórz model, ELO, turniej, Runner (wstrzyknięcie zależności)
    App->>R: run(fixed)
    R->>T: validate(fixed)
    alt scenariusz niespójny
        T-->>App: InputError
        App-->>U: komunikat błędu, kod wyjścia ≠ 0
    end
    par T wątków pobiera paczki z licznika atomowego
        loop dla każdej paczki i
            W->>W: rng = Rng(SplitMix64(S xor i))
            loop dla każdego przebiegu w paczce
                W->>T: run(fixed, rng)
                T->>E: initialState(team, rng) ×24
                loop 51 meczów
                    alt mecz ustalony w scenariuszu
                        T->>T: weź wynik z FixedResults
                    else mecz do zasymulowania
                        T->>M: play(context, matchNumber, rng)
                        M-->>T: MatchResult
                    end
                    T->>E: update(result, stany drużyn)
                end
                T-->>W: TournamentOutcome
                W->>W: localStats.record(outcome)
            end
        end
    end
    R->>R: zsumuj Stats z wszystkich paczek
    R-->>App: Stats
    App->>Rep: console / CSV / JSON
    Rep-->>U: tabele + pliki w out/
```

## 2. Determinizm — paczki, wątki i ziarna

Wynik zależy tylko od `seed` i `N`, nigdy od liczby wątków ani od kolejności ich pracy.

```mermaid
flowchart LR
    seed(["seed S, N przebiegów"]) --> split["podział na paczki<br/>0, 1, 2, …, K−1<br/>(stały rozmiar, np. 1000)"]
    split --> q[["licznik atomowy<br/>następnej paczki"]]
    q --> w1["wątek 1"]
    q --> w2["wątek 2"]
    q --> wT["wątek T"]
    w1 --> c1["paczka i → Rng(SplitMix64(S xor i))<br/>→ lokalne Stats_i"]
    w2 --> c2["paczka j → Rng(SplitMix64(S xor j))<br/>→ lokalne Stats_j"]
    wT --> c3["…"]
    c1 --> merge["Σ Stats_i<br/>(dodawanie liczników jest przemienne)"]
    c2 --> merge
    c3 --> merge
    merge --> res(["Stats — identyczne dla T = 1 i T = 8"])
```

> Ziarno należy do **paczki**, nie do **wątku**. Gdyby należało do wątku, zmiana liczby wątków zmieniałaby wyniki.

## 3. Jeden przebieg turnieju

```mermaid
flowchart TD
    start(["run(fixed, rng)"]) --> init["stany drużyn: initialState() ×24<br/>(ELO startowe + forma ~ N(0, volatility))"]
    init --> gs["FAZA GRUPOWA<br/>36 meczów, kolejki 1–3"]
    gs --> tables["6 tabel grup<br/>(tie-breakery art. 18)"]
    tables --> thirds["ranking 6 drużyn z 3. miejsc<br/>→ 4 najlepsze"]
    thirds --> combo["tabela 15 kombinacji<br/>→ kto z kim w 1/8"]
    combo --> r16["1/8 finału — mecze 37–44"]
    r16 --> qf["1/4 finału — mecze 45–48"]
    qf --> sf["1/2 finału — mecze 49–50"]
    sf --> fin["finał — mecz 51"]
    fin --> out(["TournamentOutcome"])

    subgraph each["każdy mecz"]
        direction LR
        f{"ustalony?"} -- tak --> take["weź z FixedResults"]
        f -- nie --> sim["IMatchSimulator::play"]
        take --> upd["IRatingUpdater::update"]
        sim --> upd
    end
    gs -.-> each
    r16 -.-> each
```

## 4. Symulacja jednego meczu

```mermaid
flowchart TD
    in(["MatchContext: drużyny A, B, stany, faza"]) --> eff["siła efektywna<br/>R = currentElo + formOffset + (gospodarz ? 100 : 0)"]
    eff --> diff["d = R_A − R_B"]
    diff --> lam["λ_A = μ·exp(β·d/400)<br/>λ_B = μ·exp(−β·d/400)"]
    lam --> model{"model?"}
    model -- Poisson --> p90["gole A ~ Poisson(λ_A)<br/>gole B ~ Poisson(λ_B)"]
    model -- kwadransowy --> q90["6 kwadransów:<br/>w każdym gol z p = 1 − exp(−λ/6)"]
    p90 --> ko{"faza pucharowa<br/>i remis?"}
    q90 --> ko
    ko -- nie --> res(["MatchResult"])
    ko -- tak --> et["dogrywka: 2 × 15 min<br/>(λ/6 na kwadrans)"]
    et --> ko2{"nadal remis?"}
    ko2 -- nie --> res2(["MatchResult<br/>extraTime = true"])
    ko2 -- tak --> pens["rzuty karne:<br/>5 serii, potem nagła śmierć<br/>p = 0.75 ± 0.05·penaltySkill"]
    pens --> res3(["MatchResult<br/>+ penalties"])
```

## 5. Dynamiczne ELO po meczu

```mermaid
flowchart LR
    r(["MatchResult"]) --> st{"--static-elo?"}
    st -- tak --> skip(["bez zmian"])
    st -- nie --> we["W_e = 1 / (10^(−d/400) + 1)<br/>d z ELO + premii gospodarza<br/>(bez formy)"]
    we --> w["W = 1 / 0.5 / 0<br/>(karne = remis 0.5)"]
    w --> g["G: 1 przy różnicy 0–1, 1.5 przy 2, 1.75 przy 3,<br/>1.75 + (N−3)/8 przy N ≥ 4"]
    g --> delta["ΔR = K·G·(W − W_e), K = 50"]
    delta --> apply(["currentElo_A += ΔR<br/>currentElo_B −= ΔR"])
```

## 6. Tabela grupy — tie-breakery (art. 18, z uproszczeniami)

Algorytm jest **rekurencyjny**: kryteria h2h liczy się tylko w podzbiorze drużyn, które są nadal równe.

```mermaid
flowchart TD
    s(["4 drużyny grupy"]) --> pts["sortuj po punktach"]
    pts --> tie{"są drużyny<br/>z równą liczbą punktów?"}
    tie -- nie --> done(["kolejność ustalona"])
    tie -- tak --> sub["dla każdego podzbioru równych drużyn S"]
    sub --> h2h["mini-tabela z meczów TYLKO między drużynami z S:<br/>(a) punkty h2h → (b) różnica bramek h2h → (c) bramki h2h"]
    h2h --> split{"(a)–(c) rozdzieliły<br/>część drużyn?"}
    split -- "tak, ale część nadal równa<br/>i podzbiór się zmniejszył" --> rec["(d) zastosuj (a)–(c) ponownie<br/>tylko do nadal równych"]
    rec --> h2h
    split -- "nic się nie zmieniło" --> all["(e) różnica bramek ogółem<br/>(f) bramki zdobyte ogółem"]
    split -- "wszyscy rozdzieleni" --> done
    all --> still{"nadal równe?"}
    still -- nie --> done
    still -- tak --> fallback["(g) karne, (h) fair play: POMIJAMY<br/>(i) wyższe ELO przed turniejem<br/>→ kod drużyny alfabetycznie"]
    fallback --> done
```

**Przypadki testowe z prawdziwego Euro 2024:**
- **Grupa E** — wszystkie 4 drużyny po 4 pkt. Pełna rekurencja; Rumunia przed Belgią mimo porażki 0:2 w meczu bezpośrednim.
- **Grupa C** — Dania i Słowenia równe we wszystkim do (f); w rzeczywistości rozstrzygnęło fair play, u nas ELO (uproszczenie, opisane w teście).

## 7. Scenariusz „co jeśli” — walidacja

```mermaid
flowchart TD
    f(["FixedResults z pliku"]) --> rows["dla każdego ustalonego meczu"]
    rows --> grp{"mecz grupowy<br/>(1–36)?"}
    grp -- tak --> pair{"para drużyn zgodna<br/>z terminarzem?"}
    pair -- nie --> err(["InputError"])
    pair -- tak --> ok["OK"]
    grp -- "nie (37–51)" --> deps{"wszystkie mecze, od których<br/>zależy obsada, są ustalone?"}
    deps -- nie --> err
    deps -- tak --> calc["wylicz obsadę deterministycznie<br/>(tabele → 3. miejsca → drabinka)"]
    calc --> match{"zgodna z parą z pliku?"}
    match -- nie --> err
    match -- tak --> pen{"remis bez dogrywki/karnych<br/>w fazie pucharowej?"}
    pen -- tak --> err
    pen -- nie --> ok
```

## 8. Oś czasu szans

```mermaid
flowchart LR
    all(["pełny plik wyników"]) --> cps["punkty kontrolne:<br/>start · po kolejce 1 · po kolejce 2 · po kolejce 3 ·<br/>po 1/8 · po 1/4 · po 1/2"]
    cps --> loop["dla każdego punktu k:<br/>FixedResults_k = mecze rozegrane do k"]
    loop --> mc["osobne Monte Carlo<br/>(ten sam seed)"]
    mc --> row["wiersz k: P(tytuł), P(1/8) dla 24 drużyn"]
    row --> csv[/"timeline.csv"/]
    csv --> plot["tools/plot_timeline.py<br/>(wykres liniowy)"]
```

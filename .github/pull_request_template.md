## Co i dlaczego

<!-- 1–3 zdania: co zmienia ten PR i po co. -->

**Moduł:** <!-- core / io / model / tournament / montecarlo / report / app / docs -->
**Wymagania:** <!-- np. FR-10, NFR-01 — z docs/analysis/README.md -->

## Jak sprawdzone

<!-- Wklej wynik `ctest --preset debug` (albo jego podsumowanie) i ewentualnie przykładowe wywołanie programu. -->

```
```

## Definition of Done (AGENTS.md, sekcja 8)

- [ ] Kod jest w swoim module i nie łamie kierunku zależności.
- [ ] `core/` niezmieniony — albo zmiana uzgodniona z całym zespołem (wymagane 2 akceptacje).
- [ ] Nowa logika ma testy; cały `ctest` przechodzi.
- [ ] Brak nowych ostrzeżeń; kod sformatowany `clang-format`.
- [ ] Publiczne API ma komentarze `///`.
- [ ] Losowość tylko przez `core::Rng`; brak mutowalnego stanu w obiektach współdzielonych przez wątki.
- [ ] Zaktualizowane `docs/analysis/` (i diagramy), jeśli zmieniło się zachowanie lub architektura.
- [ ] Commity w formacie Conventional Commits, autorstwa osoby, bez stopek AI.

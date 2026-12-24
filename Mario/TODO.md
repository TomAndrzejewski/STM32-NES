# TODO

Stan projektu, który nie wynika z kodu ani z historii gita. Aktualizuj przy zamykaniu punktów.

## Do sprawdzenia na płytce

- [ ] Raport faultu: tymczasowe `__builtin_trap();` zaraz po `printf_init()` w `main`.
      Oczekiwane na SWO (Debug, z debuggerem): `### FAULT: UsageFault ###`, `CFSR: 0x00010000`
      (UNDEFINSTR). Potem usunąć pułapkę.
- [ ] Monitor stosu: odczytać „Stack max usage” ze statystyk gry i porównać z wolnym RAM-em
      (ok. 74 KB między `_end` a `_estack`).

## Otwarte decyzje

- [ ] Usuwanie konstruktora kopiującego w dużych typach: A zawsze, B nigdy, C według znaczenia
      (rzeczy unikalne niekopiowalne). Znany koszt: usunięcie kopii wprost w strukturze odbiera
      jej inicjalizację agregatową (`constinit` z `.pole =`), niekopiowalna klasa bazowa jej nie odbiera.
      Najpierw samodzielne eksperymenty z `Notes/copy-elision/`.
- [ ] `-Werror=nrvo` zamiast ostrzeżenia `-Wnrvo`.
- [ ] Niespójność „pustego” obiektu: nieużywany obiekt ma `id = OBJECT_NOT_USED` (`-1`),
      a obiekty zerowane (`= {}`) mają `id = 0`. Sprawdzić, które miejsca zakładają jedno, a które drugie.

## Uzgodnione, ale jeszcze nienapisane

Pisać, gdy pojawi się pierwsze miejsce, które tego potrzebuje.

- [ ] `NotNull<T*>`: pole, które zawsze wskazuje na obiekt (asercja przy tworzeniu).
- [ ] Wspólne, małe `enum class Error` w `common` (do `std::expected`).
- [ ] Wspólny szablon operatorów `|`, `&`, `~` dla flag jako `enum class`.
- [ ] Stała `kDebug` wyprowadzona raz z `-DDEBUG` (do `if constexpr`).
- [ ] Zegar na SysTick z typami `std::chrono` jako jednostkami (`duration<uint32_t, std::milli>`).

## Nauka

- [ ] Ćwiczenie z copy elision: `Load()` zwracające `std::expected<Level, Error>`
      (opis w `Notes/copy-elision/README.md`).

## Dług techniczny

- [ ] Tablica sinusa w `Sound.cpp` jest błędna (jedyny kod wygenerowany przez LLM przed migracją):
      szczyt ok. 24162 przy indeksie ok. 71, a powinno być 32767 przy indeksie 100.
- [ ] Ostrzeżenia do włączenia w `CppStrict.h`, moduł po module, przy przepisywaniu
      (stan w Release z 24.12.2026): `old-style-cast` 64 w 14 plikach, `conversion` 17,
      `sign-conversion` 21, `shadow` 7, `pedantic` 37.
- [ ] 7 ostrzeżeń w `printf_logger.cpp` (nieużywane parametry w buildzie Release).
- [ ] Pomiar `<ranges>` przy `-O0`: ile rośnie Flash i stos w Debug w porównaniu z pętlą `for`.

## Punkt odniesienia

Ostatnia wersja w C: tag `V0.1`.

| Build | Flash (text) | RAM (bss) |
|---|---|---|
| `V0.1` Release | 55488 B | 57848 B |
| `V0.1` Debug | 71628 B | 57844 B |

## Na wydanie v1.0 (później)

- README: GIF z gry, sprzęt (własna płytka PCB z ładowaniem baterii, Nucleo i LCD na gniazdach,
  obudowa z druku 3D z głośnikiem, współautor sprzętu do wymienienia), architektura firmware
  i schemat DMA, metryki, oś czasu i czego się nauczyłem, znane problemy, krótka nota o użyciu AI.
- Porządki: usunąć z historii archiwa CMSIS, wynieść `Tescik`, `PixelArty` i `.ioc`,
  poprawić nagłówek CubeIDE w `main.cpp` i polskie komentarze w `SPI.cpp`.

# TODO

Stan projektu, który nie wynika z kodu ani z historii gita. Zamknięty punkt usuń, historię zapisuje git.

## Otwarte decyzje

- [ ] Usuwanie konstruktora kopiującego w dużych typach: A zawsze, B nigdy, C według znaczenia
      (rzeczy unikalne niekopiowalne). Znany koszt: usunięcie kopii wprost w strukturze odbiera
      jej inicjalizację agregatową (`constinit` z `.pole =`), niekopiowalna klasa bazowa jej nie odbiera.
      Najpierw samodzielne eksperymenty z `notes/copy-elision/`.
- [ ] `-Werror=nrvo` zamiast ostrzeżenia `-Wnrvo`.
- [ ] Niespójność „pustego” obiektu: nieużywany obiekt ma `id = OBJECT_NOT_USED` (`-1`),
      a obiekty zerowane (`= {}`) mają `id = 0`. Sprawdzić, które miejsca zakładają jedno, a które drugie.
- [ ] `.clang-format` ze stylem projektu (taby, układ klamer, bez sortowania include'ów i łamania komentarzy,
      `thirdparty/` wykluczone). Formatować moduł po module przy migracji, w osobnych commitach.

## Uzgodnione, ale jeszcze nienapisane

Pisać, gdy pojawi się pierwsze miejsce, które tego potrzebuje.

- [ ] `NotNull<T*>`: pole, które zawsze wskazuje na obiekt (asercja przy tworzeniu).
- [ ] Wspólne, małe `enum class Error` w `common` (do `std::expected`).
- [ ] Wspólny szablon operatorów `|`, `&`, `~` dla flag jako `enum class`.
- [ ] Stała `kDebug` wyprowadzona raz z `-DDEBUG` (do `if constexpr`).
- [ ] Zegar na SysTick z typami `std::chrono` jako jednostkami (`duration<uint32_t, std::milli>`).

## Nauka

- [ ] Ćwiczenie z copy elision: `Load()` zwracające `std::expected<Level, Error>`
      (opis w `notes/copy-elision/README.md`).

## Dług techniczny

- [ ] Tablica sinusa w `Sound.cpp` jest błędna (jedyny kod wygenerowany przez LLM przed migracją):
      szczyt ok. 24162 przy indeksie ok. 71, a powinno być 32767 przy indeksie 100.
- [ ] Ostrzeżenia do włączenia w `CppStrict.h`, moduł po module, przy przepisywaniu
      (stan w Release z 24.12.2026): `old-style-cast` 64 w 14 plikach, `conversion` 17,
      `sign-conversion` 21, `shadow` 7, `pedantic` 37.
- [ ] Pomiar `<ranges>` przy `-O0`: ile rośnie Flash i stos w Debug w porównaniu z pętlą `for`.

## Driver logowania przez SWO (`Logger.cpp`)

- [ ] Czekanie na `ITM->PORT[0]` bez limitu: zatrzymany TPIU (np. debugger zmienia konfigurację
      śledzenia przy rozłączaniu) zawiesza grę w `printf_c`. Ograniczone czekanie na znak,
      po przekroczeniu limitu zgubić znak (albo wyłączyć logowanie) i zliczyć zgubione w zmiennej
      `volatile`. Wzór: `hw/bsp/board.c` w TinyUSB.
- [ ] `printf_c` nie sprawdza `DEMCR.TRCENA`: przy `TRCENA = 0` odczyt portu ITM jest nieokreślony.
- [ ] `printf_init` programuje ITM i TPIU przed ustawieniem `TRCENA`. Działa tylko dlatego,
      że wcześniej w `main` licznik cykli DWT ustawia `TRCENA`.
- [ ] `RCC->APB2ENR |= (1 << 0)` włącza zegar TIM1, niezwiązany z SWO. Ustalić, po co to było.
- [ ] `#if SYSCLOCK_MHZ == SYSCLOCK_144MHZ` bez `BoardDefs.h`: oba makra niezdefiniowane, `0 == 0`,
      gałąź 144 MHz wybrana przypadkiem. Komentarz „2 MHz” przy gałęzi 16 MHz daje 1 MHz.
      Po poprawce włączyć `-Wundef` w flagach (dziś to jedyne 2 ostrzeżenia w projekcie).
- [ ] `C_DEBUGEN` kasuje tylko debugger albo power-on reset, więc znaczy „debug włączony od
      zasilenia”, nie „debugger teraz podpięty”. To samo sprawdzenie jest w `FaultHandler.cpp`:
      jeden właściciel i nazwa zgodna ze znaczeniem.
- [ ] Test na płytce po poprawce: licznik klatek po SWO, Disconnect i Terminate w IDE,
      wyjęcie kabla ST-Linka przy zasilaniu z baterii.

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

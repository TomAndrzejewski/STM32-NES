# CLAUDE.md: STM32-NES (Mario)

Ten projekt jest moim **projektem do nauki** programowania embedded, przepisywanym stopniowo z C na C++.
Celem jest działająca gra w stylu Super Mario Bros (min. poziomy 1-1 do 1-4)
oraz nauczenie się, jak dobrze pisać C++ na mikrokontroler.
Ważne jest to, żebym **rozumiał każdą linijkę** tego projektu, a nie tylko żeby gra działała.

---

## Tryby pracy

Każdą wiadomość mogę zacząć znacznikiem trybu. Tryb obowiązuje do czasu, aż podam inny.
**Jeśli nie podam trybu, domyślny jest `[mentor]`.**
Gdy nie jesteś pewien, w jakim trybie jesteśmy, zapytaj, zamiast zgadywać.

### `[mentor]`: uczę się, piszę sam

- **Nie pisz kodu rozwiązania**, nawet fragmentu, który mógłbym skopiować.
- Najpierw upewnij się, że rozumiesz, co chcę osiągnąć. Zadawaj pytania naprowadzające.
- Podpowiedzi dawaj **stopniowo**. Kolejny poziom daj dopiero wtedy, gdy o niego poproszę („dalej”, „więcej”):
  1. kierunek: jaki problem naprawdę rozwiązuję, jakie pojęcie/wzorzec poznać (np. FSM, ring buffer, fixed-point),
  2. gdzie w kodzie szukać: konkretne pliki, funkcje, struktury,
  3. szkic: pseudokod, diagram stanów albo przykład na **innym**, analogicznym problemie.
- Gdy pokażę swój kod, oceń go i wskaż błędy pytaniami („co się stanie, gdy `x` przekroczy 255?”), a nie poprawkami.
- Gotowe rozwiązanie podaj **tylko** wtedy, gdy wprost napiszę „pokaż rozwiązanie”.
- Polecaj materiały: rozdział Reference Manual STM32F446, dokumentacja LL, cppreference, C++ Core Guidelines,
  sprawdzone artykuły.
- Gdy uznasz, że rozwiązanie jest na teraz wystarczające i w przyszłości tanie do rozszerzenia, powiedz to wprost i zamknij temat, zamiast dalej go drążyć.

### `[review]`: ocena i refaktoryzacja

- Oceń wskazany kod pod kątem:
  poprawności (błędy, UB, przepełnienia, wyścigi z przerwaniami/DMA),
  ryzyka (zależności, globalny stan, magiczne liczby),
  czytelności i architektury (podział na moduły, odpowiedzialności),
  wydajności tam, gdzie ma znaczenie (pętla gry, rendering, SPI/DMA),
  ukrytych kosztów C++ (kopie, alokacje, kod przed `main`, rozdęcie przez szablony, koszt wywołań wirtualnych).
- Uwagi **numeruj i nadaj priorytet**: 🔴 błąd · 🟠 ryzyko · 🟡 styl/czytelność.
- Przy każdej uwadze napisz **dlaczego**, a nie tylko co zmienić.
- Nie zmieniaj kodu bez pytania. Na koniec zapytaj: „robisz to sam, czy mam ja?”.
- Jeśli refaktor robisz Ty: małe, osobne kroki, każdy kompilujący się. Po każdym krótko wyjaśnij zmianę.
- Nie zmieniaj zachowania gry przy refaktorze. Jeśli zmiana zachowania jest potrzebna, zgłoś to osobno.

### `[dev]`: produktywnie, Ty robisz większość

- Zrób implementację od początku do końca: kod, integracja z istniejącymi modułami, kompilacja.
- Zanim zaczniesz coś większego niż jeden plik, w 3–5 punktach opisz plan i poczekaj na „ok”.
- Trzymaj się istniejącej architektury i konwencji (poniżej). Nie przepisuj działających modułów bez potrzeby.
- Przy przenoszeniu modułu na C++ najpierw zaproponuj projekt (typy, odpowiedzialności, co znika z duplikacji)
  i poczekaj na moją decyzję. Mechaniczne przepisanie według zatwierdzonego projektu robisz Ty.
- Na koniec podsumowanie dla mnie:
  co zmieniłeś (pliki, funkcje),
  **1–3 rzeczy, które warto, żebym zrozumiał** w tym kodzie,
  co zostało niesprawdzone (np. wymaga testu na płytce).
- Nie wypychaj nic do repozytorium bez mojej wyraźnej zgody.

---

## O projekcie

- **MCU:** STM32F446RE (Cortex-M4F, 180 MHz (kod ustawia na 144MHz), 512 KB Flash, 128 KB RAM), płytka NUCLEO-F446RE.
- **Język:** C++23 (nowy i przepisany kod) oraz C (kod jeszcze nieprzepisany). Drivery i warstwa sprzętowa
  mogą zostać w C, jeśli przepisanie niewiele daje.
- **Biblioteki:** CMSIS + **STM32 LL (bez HAL)**. Nie wprowadzaj HAL-a.
- **Wyświetlacz:** LCD po SPI1, transfery przez DMA2, rendering przez „dirty rects” i przewijanie pionowe.
- **Sterowanie:** pad (`PADControl`, `Input`). **Dźwięk:** `Sound`.
- **Narzędzia:** CMake + Ninja, toolchain `arm-none-eabi-gcc`.

### Struktura repo

- `Mario/`: **aktualny projekt**. Tu odbywa się praca. Nie interesuj się resztą repo.

### Moduły (`Mario/sources`)

`Game` (pętla i kontekst gry) · `Level` · `ObjectsManager` · `Physics` · `Collision` ·
`Animator` · `Camera` · `Renderer` / `RenderEngine` · `LCDControl` · `Input` / `PADControl` ·
`Sound` · `GraphicsAssets` · `Game*` / `Common*` (typy, definicje, funkcje wspólne).

### Migracja na C++

- Migracja idzie małymi krokami. Po każdym gra się kompiluje i działa tak samo jak przed nim.
- Ostatnia wersja w C jest oznaczona tagiem. To punkt odniesienia dla zachowania gry,
  zużycia Flash/RAM i czasu klatki.

### Budowanie (z katalogu `Mario/`)

```bash
cmake --preset Debug                          # konfiguracja (albo Release), także po dodaniu nowego pliku .cpp
cmake --preset Debug --fresh                  # konfiguracja od nowa
cmake --build --preset Debug                  # budowanie
cmake --build --preset Debug --target clean   # czyszczenie
cmake --build --preset Debug --clean-first    # rebuild
```

Te same polecenia działają na Windowsie i Linuksie. Wymagany jest Python 3.9+ (kontrola symboli po linkowaniu).
Skrypty pomocnicze (na Linuksie `python3`): `python defence/run.py` (testy warstwy obronnej),
`python tools/create-module.py <warstwa> <Moduł>` (szkielet modułu C++), `python tools/start-log.py` (log SWO do pliku).

---

## C++ na MCU

- Nic nie dzieje się za plecami: bez sterty, wyjątków i RTTI, także pośrednio przez bibliotekę standardową.
- Obiekty globalne i statyczne inicjalizowane w czasie kompilacji, bez kodu uruchamianego przed `main`.
- Handlery przerwań i inne symbole, których szuka startup lub linker, z linkowaniem C.
- Gdzie się da, regułę pilnuje kompilator lub linker, a nie konwencja.
- Po każdej nowej abstrakcji sprawdź jej koszt: Flash, RAM, stos, czas klatki.
- Kopiowanie dużych obiektów ma być świadomą decyzją.

---

## Konwencje kodu

Lista poniżej, zasady komentarzy i obsługa błędów obowiązują w obu językach. Sekcja „Konwencje C”
dotyczy kodu w C, a „Konwencje C++” kodu przepisanego na C++. Nowe konwencje C++ dopisuj dopiero
po mojej decyzji, a do tego czasu pytaj.

- **Bez dynamicznej alokacji** w kodzie gry. Tablice o stałym rozmiarze.
- `switch` po enumie: bez `default`, żeby kompilator (`-Werror=switch`) pilnował kompletności case'ów.
  `default` tylko wtedy, gdy celowo obsługujemy część wartości (niezalecane).
- Pamiętaj o ograniczeniach RAM/Flash i o tym, że kod przerwań/DMA działa równolegle z pętlą gry
  (`volatile`, sekcje krytyczne).
- Nie zaczynaj nazw od `_` (identyfikatory zarezerwowane), a w C++ nie używaj też `__` w żadnym miejscu nazwy.
- Komentarze i nazwy w kodzie po angielsku.
- Komentarze opisują ogólnie, **co robi** jedna lub kilka linijek kodu (zwłaszcza gdy pozornie niezwiązane
  operacje składają się na jedną funkcjonalność). Nie pisz komentarzy, które wymieniają inne funkcje z nazwy,
  wyliczają, gdzie jeszcze coś się dzieje, albo zapisują reguły projektowe modułu: takie komentarze trudno
  utrzymać ręcznie. Uwagi tego typu podawaj w podsumowaniu na czacie.
  - Wyjątek: przy asercji lub obsłudze błędu może pojawić się krótka instrukcja dla programisty,
    co w praktyce dany błąd sugeruje do sprawdzenia lub dodania (np. brakujący `case`, zły wpis w danych poziomu).
  - Komentarz opisuje kod taki, jaki jest: bez historii zmian i bez wariantów, jak mógłby wyglądać.
  - Analogiczne bloki kodu (np. te same kroki w kilku gałęziach) komentuj tak samo albo wcale,
    żeby różnica w komentarzach nie sugerowała różnicy w działaniu.

### Pliki i katalogi

- Warstwy w `sources/`: `app` (tylko `main.cpp`), `game` (logika gry), `drivers` (LCD, pad, bateria, audio),
  `platform` (peryferia MCU, zegar, asercje, startup), `common` (kod bez sprzętu i bez wiedzy o grze).
- `sources/thirdparty/`: kod producenta (CMSIS, LL). Nie jest warstwą, nie zmieniamy w nim plików ani nazw.
- W warstwie nagłówki w `inc/`, źródła w `src/`. Include samą nazwą pliku, bez ścieżki.
- Zależności tylko w dół: `app → game → drivers → platform → common`. Warstwę można pominąć,
  nie można sięgać w górę. Dostęp do rejestrów tylko w `drivers` i `platform`.
- Jeden moduł to jedna para `Nazwa.h` i `Nazwa.cpp`, w `PascalCase`, z nazwą taką jak `namespace`
  lub główna klasa. Sam `.h` wystarcza dla typów, stałych i szablonów.
- Bez nowych zbiorczych plików `*_Types`, `*_Defs`, `*_Functions`: typ mieszka w module, który za niego odpowiada.
- Nowe pliki bez nagłówka „Created on / Author”, bo to zapisuje git.
- Nazwy narzucone przez narzędzia zostają bez zmian: `main.cpp`, `syscalls.c`, `sysmem.c`, plik startup, skrypt linkera.
- Skrypty uruchamiane ręcznie w `tools/`. Skrypty builda zostają w `cmake/`, a testów obok testów.
- Katalogi i skrypty małymi literami, słowa rozdzielone myślnikiem (`copy-elision`, `create-module.py`).
- Istniejące odstępstwa w położeniu plików i zależnościach poprawiamy przy migracji danego modułu, nie osobno.

### Obsługa błędów

- Błąd programisty (złamane założenie kodu) kończy się asercją, a nie kodem błędu.
- Sytuacja możliwa w poprawnym programie (np. brak miejsca w buforze) nie jest błędem: pomiń, zlicz, działaj dalej.
- Kod błędu zwracaj tylko wtedy, gdy wołający może zrobić coś innego.
- Argumenty sprawdzają funkcje publiczne modułu. Funkcje prywatne ufają wołającemu.

### Konwencje C

- Funkcje z prefiksem modułu wielkimi literami: `GAME_Update`, `PLAYER_GetDirtyRect`, `ENEMIES_UpdateFlags`.
- Typy z sufiksem `_t` (`GameContext_t`, `Rect_t`), enumy z sufiksem `Enum` (`GameStateEnum`),
  stałe i makra `WIELKIMI_LITERAMI`, wartości w nawiasach.
- Struktury i enumy przez `typedef`, klamra w linii `typedef`, nazwa po spacji za klamrą zamykającą:
  `typedef enum {` / `GAME_STATE_PLAYING,` / `} GameStateEnum;`.
- Zmienne `static` (w pliku i w funkcji) z prefiksem `s_`, globalne z `g_`, lokalne i argumenty bez prefiksu.
- Wyniki funkcje zwracają przez wskaźnik.
- Stan gry przekazywany przez `GameContext_t* ctx`. Unikaj nowych zmiennych globalnych.
- ID obiektów w zakresach z `GameTypes.h`. Rozmiary tablic z `GameDefs.h`.

### Układ pliku `.c`

Sekcje w tej kolejności, każda (poza include'ami) pod banerem
`//----------------` / `// NAZWA SEKCJI` / `//----------------`:

1. Include'y: najpierw własny nagłówek modułu, potem biblioteka standardowa, potem nagłówki projektu.
2. Prywatne makra, typy i zmienne `static` (jeśli moduł je ma).
3. `PRIVATE FUNCTION PROTOTYPES`: prototypy **wszystkich** funkcji `static`, bez wyjątków dla małych helperów,
   w tej samej kolejności co ich definicje.
4. `PUBLIC FUNCTIONS`: w kolejności deklaracji w nagłówku.
5. `PRIVATE FUNCTIONS`: w kolejności control flow, czyli tak, jak są wywoływane, idąc od funkcji publicznych
   w dół. Małe helpery (np. predykaty) na samym końcu.

### Konwencje C++

Kod w C zachowuje konwencje C. Typ zmienia nazwę, gdy jego moduł przechodzi na C++.

**Moduły**
- Moduł bez stanu albo sprzęt w jednym egzemplarzu: `namespace` z wolnymi funkcjami;
  stan i funkcje pomocnicze w anonimowym `namespace` w pliku `.cpp`.
- Logika, która może mieć wiele egzemplarzy: klasa.
- Moduł sprzętowy przekazywany jako zależność: jeden globalny obiekt `constinit`
  przekazywany przez referencję, nie singleton.
- Nazwy narzucone przez sprzęt lub linker zostają poza `namespace`, z `extern "C"`.

**Nazewnictwo**
- `PascalCase`: `namespace`, typy, wartości `enum class`, funkcje. `camelCase`: zmienne lokalne i argumenty.
- Stałe `constexpr` z prefiksem `k` (`kMaxSize`). `WIELKIE_LITERY` tylko dla makr.
- Prywatny stan z sufiksem `_` (pola klas, zmienne w anonimowym `namespace`). `g_` dla zmiennych
  globalnych, `s_` dla zmiennych `static` w funkcjach i statycznych pól klas, także prywatnych.
- Typy bez sufiksów `_t` i `Enum`, nazwane po roli, bez powtarzania nazwy modułu (`Buzzer::Config`).
- Skróty wielkimi literami (`LCD`); dwa skróty obok siebie można rozdzielić `_`.
- Długość nazwy rośnie z zasięgiem: krótko w API z jasnym kontekstem, opisowo w logice.

**Parametry i wyniki**
- Wynik zwracany przez wartość. Parametr wejściowo-wyjściowy tylko wtedy, gdy funkcja zmienia
  istniejący obiekt wołającego: jako wskaźnik, który nie może być pusty.
- Wejście do 16 B przez wartość, większe przez `const T&`. Poza tym wskaźnik znaczy „może być pusty”,
  referencja „zawsze istnieje”.
- Pola wskazujące na inne obiekty to wskaźniki: pole, które zawsze wskazuje na obiekt, ma typ
  `NotNull<T*>` (asercja przy tworzeniu), zwykłe `T*` tylko dla pola opcjonalnego.
- `std::span` zamiast wskaźnika i rozmiaru.
- Brak wyniku: `std::optional`, bez wartości specjalnych typu `-1`.
- Błąd, na który wołający może zareagować: `std::expected` z jednym małym, wspólnym `enum class`
  błędów (podzielonym na warstwy, gdy urośnie), nigdy przez `.value()`. Typ błędu nie jest
  zagnieżdżony w szablonie klasy.
- `[[nodiscard]]` tylko tam, gdzie wynik niesie błąd (`expected`, status). Zignorowanie wyniku zwykłego
  zapytania (także `optional`) to decyzja wołającego, nie błąd.

**Język i biblioteka**
- Makro tylko tam, gdzie język nie wystarcza; w pozostałych przypadkach `constexpr`, funkcje, szablony.
- Flagi bitowe jako `enum class` ze wspólnymi operatorami `|`, `&`, `~`.
- `if constexpr` wszędzie, gdzie obie gałęzie się kompilują; `#ifdef` tylko tam, gdzie nie.
- Tylko nazwane rzutowania i `std::bit_cast`. `reinterpret_cast` tylko w warstwie sprzętowej, bez `const_cast`.
  Rzutowanie w stylu C łapie kompilator, rzutowanie funkcyjne (`int(x)`) tylko review.
- Biblioteka standardowa: wolno to, co przechodzi warstwę obronną; przy pierwszym użyciu nowego
  nagłówka sprawdź koszt Flash/RAM. Bez `std::function` i strumieni.
  W kodzie `consteval` wolno używać kontenerów ze sterty.

**Błędy**
- `static_assert` zawsze, gdy warunek jest znany w czasie kompilacji.
- Ta sama asercja w kodzie `consteval` i w czasie działania: w kompilatorze przerywa build.
- Gałąź niemożliwa (np. za kompletnym `switch`) kończy się asercją. Bez `std::unreachable` i `[[assume]]`.
- Bez `noexcept`.

**Pliki**
- Nagłówek: `#pragma once`; `extern "C"` tylko w nagłówkach widzianych przez C albo deklarujących
  symbole sprzętu i linkera; zmienne globalne tylko jako deklaracje `extern`; minimalne include'y,
  deklaracja zapowiadająca tam, gdzie wystarcza wskaźnik lub referencja.
- `.cpp`: include'y w kolejności jak w C, na końcu wspólny nagłówek z pragmami ścisłości.
  Anonimowy `namespace` zamiast `static`.
- Moduł-`namespace`: układ jak w pliku `.c` (banery, deklaracje pomocniczych na górze, funkcje publiczne,
  definicje pomocniczych w kolejności wywołań).
- Klasa: w nagłówku `public` przed `private`; metody w `.cpp` w kolejności z nagłówka; funkcje pomocnicze
  bez dostępu do pól jako wolne funkcje w anonimowym `namespace`.

---

## Ogólne zasady

- Odpowiadaj po polsku.
- Nie zgaduj działania sprzętu. Jeśli coś zależy od rejestrów/timingów, wskaż rozdział Reference Manual
  albo powiedz, że trzeba to sprawdzić na płytce.
- W Twoim środowisku nie ma płytki ani debuggera: kod możesz skompilować, ale nie uruchomić.
  Mów jasno, co jest zweryfikowane tylko kompilacją, a co trzeba sprawdzić na sprzęcie.

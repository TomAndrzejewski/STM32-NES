# C++ defence layer

C++ can do things "behind your back": allocate on the heap, pull in exception
machinery, run code before `main()`, rename functions. On a PC this costs a bit
of performance. On an MCU with 128 KB RAM, where the stack and the heap share the free
RAM above `.bss`, it hangs the firmware, often long after the faulty line was written.

The rules below make each of these problems **fail the build** instead of the MCU.

## Three layers

| Layer | Where | What it does |
|---|---|---|
| 1. Compiler | `cmake/MarioTarget.cmake` | C++23 with `-fno-exceptions`, `-fno-rtti`, `-fno-threadsafe-statics`, stack frame limit of a single function, C++ warnings as errors |
| 2. Linker | `cmake/MarioTarget.cmake` | allocation functions are wrapped (`--wrap`) and the wrappers do not exist, so any heap use is an undefined reference |
| 3. Symbol check | `cmake/check_elf_symbols.py` | after every link, scans the elf and object files for forbidden symbols and fails with an explanation |
| Runtime traps | `sources/platform/src/CppRuntime.cpp` | C++ runtime hooks the compiler may reference (`operator delete`, `__cxa_pure_virtual`) end in `BOARD_ASSERT` |
| Fault report | `sources/platform/src/FaultHandler.cpp` | HardFault, MemManage, BusFault and UsageFault print where and why they happened instead of looping silently |
| Stack monitor | `sources/platform/src/StackMonitor.cpp` | free RAM is filled with a pattern at start, the deepest stack use is reported with the game statistics |

The game and every test image use the same `mario_configure_target()`, so the tests
check exactly the settings the game is built with.

### Same verdict in Debug and Release

Paths to `abort()` (`value()`, `at()`, ...) can only be judged on optimized code:
at `-O0` the compiler keeps dead branches, e.g. an unreachable "throw" inside
`std::visit`, and a correct program would fail the Debug build.

So outside Release every image gets a twin `<name>_o2check.elf`, built from the same
sources with Release flags. The twin is built first and checked with all rules.
The `-O0` image skips only the rules that depend on optimization. As a result
the Debug build fails exactly when the Release build would.

## Tests

Every file in `tests/` is a tiny firmware image that deliberately does one forbidden
thing. Its header says what is defended, what would happen on the board without
the defence, and what build output is expected.

| Test | Defends against | Without the defence | Caught by |
|---|---|---|---|
| `00_allowed` | — | shows what is allowed: `constexpr`, `constinit`, `std::array`, templates, `std::expected` without `value()`, `extern "C"` handler | builds |
| `01_heap_new` | heap via `new` | the heap grows towards the stack until they collide | linker |
| `02_heap_vector` | heap hidden in containers | `std::vector` fails only under load | linker |
| `03_exceptions_throw` | `throw` | tens of KB of unwinder, heap allocation on throw | compiler |
| `04_rtti` | `dynamic_cast` / `typeid` | type info of every polymorphic class in Flash | compiler |
| `05_library_throw` | library functions that throw (`at()`) | exception code pulled in, MCU ends in `abort` | symbol check |
| `06_expected_value` | `std::expected::value()` | on error calls `abort()`, MCU silently hangs in `_exit` | symbol check |
| `07_static_constructor` | code before `main()` | constructor touches peripherals before clocks are on | symbol check |
| `08_static_destructor` | global destructors | registered at startup for an exit that never happens | symbol check |
| `09_isr_mangled` | handler without `extern "C"` | vector table keeps `Default_Handler`, first interrupt hangs the MCU | symbol check (object files) |
| `10_local_static` | thread-safe guards of local statics | lock taken on first call, deadlock when an interrupt races the main loop | compiler flag, builds |
| `11_stack_copy` | big struct passed by value | hidden copies make the stack grow into `.bss` and corrupt it | compiler |
| `12_variant_visit` | false alarm on dead code at `-O0` | correct `std::visit` would fail the Debug build | builds (twin image) |
| `13_virtual_interface` | virtual destructor needing the heap | any class with a virtual destructor fails to link | builds (runtime traps) |
| `14_atomic64` | `std::atomic<uint64_t>` | M4 has no 64-bit atomic instructions | linker |
| `15_chrono_clock` | standard clocks (`steady_clock`, `system_clock`, `time()`) | link against a stub that always fails, time is meaningless | symbol check |

## Running

From `Mario/`, after `cmake --preset Debug` and `cmake --preset Release`:

```bash
python defence/run.py     # python3 on Linux
```

Both configurations are tested by default, `python defence/run.py Debug` (or `Release`) tests one.

`PASS` means the defence worked: the image built when it should, or the build failed
with the expected message. Logs of every test are in `build/<type>/defence_logs/`.

## Reading a failure in the game build

- `undefined reference to '__wrap_malloc'` (or `__wrap_free`, `__wrap__malloc_r`):
  something uses the heap. The linker message names the object file that calls it.
- `FORBIDDEN SYMBOL: ...` followed by `->` and a reason: the symbol check found it.
  In a Debug build it may come from `Mario_o2check.elf`, the twin built with Release flags.
  To see who pulls the symbol in, search for it in the `.map` file next to the elf.
- `stack usage is N bytes`: a single function needs more stack than allowed,
  usually because of a big local object or a copy of one.
- `undefined reference to '__atomic_..._8'`: a 64-bit atomic. Use a 32-bit one,
  or protect the 64-bit value with a critical section.
- `-Werror=suggest-override`, `overloaded-virtual`, `non-virtual-dtor`, `extra-semi`,
  `zero-as-null-pointer-constant`, `unused-result`: rules for C++ code, enforced from the start.
  `unused-result` fires when a `[[nodiscard]]` result is ignored.
- `-Wnrvo` (a warning, not an error): a named local is copied on return instead of
  being built in the caller's place.
- `-Werror=old-style-cast`: comes from `CppStrict.h`, included last in every file
  rewritten in the C++ style. Other useful warnings (`conversion`, `sign-conversion`,
  `shadow`, `pedantic`) still fire on the code written in C style and go into
  `CppStrict.h` when the code is ready for them.

## Reading a fault on the board

A fault prints over SWO when a debugger is attached, in both Debug and Release:

```
### FAULT: BusFault ###
PC: 0x... LR: 0x... xPSR: 0x... EXC_RETURN: 0x...
CFSR: 0x... HFSR: 0x...
BFAR: 0x...
```

- `PC` is the instruction that faulted: find it in `Mario.list` or with `arm-none-eabi-addr2line -e Mario.elf <PC>`.
- `CFSR` says why (bit meanings in PM0214, System control block: CFSR, HFSR, MMFAR, BFAR).
- `MMFAR` / `BFAR` are printed only when valid: the data address that caused the fault.
- The same values stay in RAM in `(anonymous namespace)::info_` of `FaultHandler.cpp`,
  readable with a debugger also in Release.
- With a debugger attached the core stops on a breakpoint, without one it loops.

## Standard library cheat sheet

The defence catches the heap, exceptions and `abort`. It does not see code size,
RAM use or a function that links but does nothing useful on this board.

| Group | Headers | Why |
|---|---|---|
| Free to use | `<array>`, `<span>`, `<optional>`, `<expected>`, `<variant>`, `<type_traits>`, `<concepts>`, `<utility>`, `<cstdint>`, `<limits>`, `<bit>`, `<string_view>`, `<algorithm>`, `<numeric>` | header-only, no heap, cost like hand-written code |
| Check the cost on first use | `<ranges>` views, `<chrono>`, `<atomic>` | work, but can surprise (see below) |
| Not used | `vector`, `string`, `map`, `list`, `unordered_*`, `std::function`, `<iostream>`, `<format>`, `<regex>`, `<thread>`, smart pointers | heap (the linker stops them anyway) or a lot of Flash |

Containers that use the heap are fine inside `consteval` code: it runs in the compiler,
nothing reaches the MCU. `throw` and `dynamic_cast` still do not compile there. The same
code in a `constexpr` function called at run time fails to link.
Instead of `std::function` use a function pointer or a template parameter.

Risks of the "check the cost" group:

- `<ranges>`: each view is a few layers of templates. At `-O2` they melt into a plain
  loop, at `-O0` every layer is a function call, so Debug gets bigger and slower and
  may hit the stack frame limit. A view only points at data: a view of a temporary
  dangles.
- `<chrono>`: the standard clocks have no time source here.
  `std::chrono::steady_clock::now()` would link against a stub that always fails,
  so the symbol check rejects it (`15_chrono_clock`). Build a clock on SysTick
  and use chrono types only as units. `std::chrono::milliseconds`
  stores an `int64_t` (64-bit math is a library call on M4), prefer
  `duration<uint32_t, std::milli>`. `duration<double>` means software `double` math.
- `<atomic>`: one operation is atomic, a sequence of them is not (use a critical section).
  It does not synchronize with DMA. Types bigger than 4 bytes fail to link
  (`14_atomic64`). The default `seq_cst` order adds `DMB` barriers: a few cycles.

## Polymorphism on this MCU

- A global object of a class with virtual functions is fine when its destructor is
  trivial: give the interface a protected non-virtual destructor (see `13_virtual_interface`).
- A virtual destructor makes the class non-trivially destructible: fine for objects on
  the stack, forbidden for global ones (registered at exit, see `08_static_destructor`).

## Adding a test

Drop a new `tests/NN_name.cpp` with the four header lines (`DEFENCE`, `WITHOUT IT`,
`CAUGHT BY`, `EXPECT`) and a `main()`. `run.py` picks it up automatically.

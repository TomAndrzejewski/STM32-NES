# C++ defence layer

C++ can do things "behind your back": allocate on the heap, pull in exception
machinery, run code before `main()`, rename functions. On a PC this costs a bit
of performance. On an MCU with 128 KB RAM and a 1 KB stack it hangs the firmware,
often long after the faulty line was written.

The rules below make each of these problems **fail the build** instead of the MCU.

## Three layers

| Layer | Where | What it does |
|---|---|---|
| 1. Compiler | `cmake/MarioTarget.cmake` | C++23 with `-fno-exceptions`, `-fno-rtti`, `-fno-threadsafe-statics`, stack frame limit of a single function |
| 2. Linker | `cmake/MarioTarget.cmake` | allocation functions are wrapped (`--wrap`) and the wrappers do not exist, so any heap use is an undefined reference |
| 3. Symbol check | `cmake/check_elf_symbols.sh` | after every link, scans the elf and object files for forbidden symbols and fails with an explanation |

The game and every test image use the same `mario_configure_target()`, so the tests
check exactly the settings the game is built with.

## Tests

Every file in `tests/` is a tiny firmware image that deliberately does one forbidden
thing. Its header says what is defended, what would happen on the board without
the defence, and what build output is expected.

| Test | Defends against | Without the defence | Caught by |
|---|---|---|---|
| `00_allowed` | — | shows what is allowed: `constexpr`, `constinit`, `std::array`, templates, `std::expected` without `value()`, `extern "C"` handler | builds |
| `01_heap_new` | heap via `new` | works until the 512 B heap runs out | linker |
| `02_heap_vector` | heap hidden in containers | `std::vector` fails only under load | linker |
| `03_exceptions_throw` | `throw` | tens of KB of unwinder, heap allocation on throw | compiler |
| `04_rtti` | `dynamic_cast` / `typeid` | type info of every polymorphic class in Flash | compiler |
| `05_library_throw` | library functions that throw (`at()`) | exception code pulled in, MCU ends in `abort` | symbol check |
| `06_expected_value` | `std::expected::value()` | on error calls `abort()`, MCU silently hangs in `_exit` | symbol check |
| `07_static_constructor` | code before `main()` | constructor touches peripherals before clocks are on | symbol check |
| `08_static_destructor` | global destructors | registered at startup for an exit that never happens | symbol check |
| `09_isr_mangled` | handler without `extern "C"` | vector table keeps `Default_Handler`, first interrupt hangs the MCU | symbol check (object files) |
| `10_local_static` | thread-safe guards of local statics | lock taken on first call, deadlock when an interrupt races the main loop | compiler flag, builds |
| `11_stack_copy` | big struct passed by value | copy overflows the 1 KB stack and corrupts RAM | compiler |

## Running

From `Mario/`, after `./ctarget.sh R B` (or `D`):

```bash
defence/run.sh R
```

`PASS` means the defence worked: the image built when it should, or the build failed
with the expected message. Logs of every test are in `build/<type>/defence_logs/`.

## Reading a failure in the game build

- `undefined reference to '__wrap_malloc'` (or `__wrap_free`, `__wrap__malloc_r`):
  something uses the heap. The linker message names the object file that calls it.
- `FORBIDDEN SYMBOL: ...` followed by `->` and a reason: the symbol check found it.
  To see who pulls the symbol in, search for it in the `.map` file next to the elf.
- `stack usage is N bytes`: a single function needs more stack than allowed,
  usually because of a big local object or a copy of one.

## Adding a test

Drop a new `tests/NN_name.cpp` with the four header lines (`DEFENCE`, `WITHOUT IT`,
`CAUGHT BY`, `EXPECT`) and a `main()`. `run.sh` picks it up automatically.

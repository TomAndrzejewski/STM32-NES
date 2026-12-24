# Copy elision: demos

Small programs from the copy elision lesson (2026-12-24). They are not part of the firmware
build. The CMake project does not see this folder.

## Running

`demo*.cpp` run on the PC. Each `Tracer` prints which constructor ran:

```bash
g++ -std=c++23 -O2 demo4.cpp -o demo4 && ./demo4
```

`t*.cpp` are compile-only checks. Some of them fail on purpose (deleted copy, lost aggregate
initialization). `-Wnrvo` needs the ARM compiler (GCC 14), the host g++ 13 does not know it:

```bash
arm-none-eabi-g++ -mcpu=cortex-m4 -mthumb -std=c++23 -Wnrvo -c t1.cpp -o /dev/null
```

Change one `return` at a time, predict the output first, then check it.

| File | Shows |
|---|---|
| `demo.cpp` | prvalue, named local (NRVO), `return std::move`, two named locals |
| `demo2.cpp` | returning a parameter and a member: always a copy or move |
| `demo3.cpp` | `?:` on two locals versus `if` with two returns versus one local |
| `demo4.cpp` | `std::optional` and `std::expected`: which return styles cost nothing |
| `t1.cpp` | the same cases without printing, for `-Wnrvo` |
| `t2.cpp`, `t5.cpp` | deleted copy constructor: a prvalue return compiles, a named return does not |
| `t6.cpp` | deleted copy kills aggregate (designated) initialization; a non-copyable base keeps it |

## What the lesson established

- In `return` or `T x = ...` ask: a recipe (prvalue) or an existing object?
  A recipe means zero copies, guaranteed since C++17. A bare name of a local means NRVO, which
  is allowed but not guaranteed; `-Wnrvo` reports when it does not happen (same verdict at
  `-O0` and `-O2` with GCC 14.3). Anything else (a parameter, a member, `?:` on variables,
  `return std::move(x)`) means a copy or a move for sure.
- For a type that keeps its data inline (no external resources) a move costs the same as a copy.
- With `optional` and `expected` the returned object is the wrapper. `return T{...}` costs one
  move, and `-Wnrvo` stays silent. Zero-cost styles: a recipe for the wrapper on every path
  (`std::in_place`, `std::make_optional`, `std::nullopt`, `std::unexpected`), or one named
  wrapper returned on every path. Mixing the two breaks NRVO.
- Blind spots of `-Wnrvo`: returning a parameter or a member, `?:`, `return T{}` into
  `optional` or `expected`.

## Exercise left open

```cpp
std::expected<Level, Error> Load(...)
{
    Level lvl;
    if (/* bad data */) {
        return std::unexpected(Error::...);
    }
    // ... fill lvl ...
    return lvl;
}
```

How many copies or moves of `Level` happen on the success path, and why? How would you write
it with zero?

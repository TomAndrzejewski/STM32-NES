#!/usr/bin/env python3
"""Fail the build when the linked firmware contains forbidden C++ runtime symbols.

Usage: check_elf_symbols.py [--skip-optimized-rules] <path to nm> <path to elf> [object files...]

Some rules (paths to abort) are valid only for optimized code: without optimization
the compiler keeps dead branches, e.g. an unreachable "throw" inside std::visit.
An unoptimized image is checked with --skip-optimized-rules, and those rules are
checked on a twin image built with Release flags instead.

Object files are checked for interrupt handlers with C++ names, because such
a handler is never referenced and may be removed from the elf by the linker.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

HANDLER_RULE = (
    r"^_Z[0-9]+[A-Za-z0-9_]*Handler",
    'interrupt handler with a C++ (mangled) name never reaches the vector table: declare it extern "C"',
)

# Each rule: (regex on the raw, mangled symbol name, message)

# Rules independent of optimization level
RULES = [
    (r"^(malloc|calloc|realloc|free|_malloc_r|_calloc_r|_realloc_r|_free_r|_sbrk|_sbrk_r)$",
     "heap allocation: use fixed-size storage instead"),
    (r"^(__cxa_throw|__cxa_allocate_exception|__cxa_begin_catch|__cxa_rethrow|__gxx_personality_v0)$",
     "exception machinery pulled in"),
    (r"^(_Unwind_|__aeabi_unwind_cpp_pr)",
     "exception unwinder pulled in"),
    (r"^_GLOBAL__sub_I_",
     "code runs before main(): a global/static object needs a constexpr constructor (use constinit)"),
    (r"^(__aeabi_atexit|__cxa_atexit|atexit|__register_exitproc)$",
     "global/static object with a destructor registered at exit: make it trivially destructible"),
    (r"^__cxa_guard_(acquire|release|abort)$",
     "thread-safe guard of a function-local static"),
    (r"^_ZT[IS]",
     "RTTI type info pulled in"),
    (r"^(_gettimeofday|_ZNSt6chrono3_V212(steady|system)_clock3nowEv)$",
     "standard clock with no time source on this board (the stub always fails): build a clock on SysTick"),
    HANDLER_RULE,
]

# Rules valid only for optimized code
OPTIMIZED_RULES = [
    (r"^_ZSt[0-9]+__throw_",
     "library function that throws (e.g. at(), value(), container overflow): use a non-throwing alternative"),
    (r"^_ZSt9terminatev$",
     "std::terminate pulled in: some library code can throw"),
    (r"^abort$",
     "abort() pulled in: the MCU would silently hang in _exit (e.g. std::expected::value() on error)"),
]


def run_tool(*args):
    """Return the output lines of a toolchain program, raise when it fails."""
    result = subprocess.run([str(arg) for arg in args], check=True, stdout=subprocess.PIPE, encoding="utf-8")
    return result.stdout.splitlines()


def read_elf_symbols(nm, elf):
    """Return raw names of all symbols in the linked image."""
    return [line.split()[-1] for line in run_tool(nm, elf) if line.strip()]


def read_object_symbols(nm, objects):
    """Return (file name, raw symbol name) pairs defined in the object files."""
    if not objects:
        return []

    symbols = []
    # -A starts every line with the path of the file: "<path>:<address> <type> <name>"
    for line in run_tool(nm, "--defined-only", "-A", *objects):
        location, _, name = line.rsplit(maxsplit=2)
        symbols.append((Path(location.rsplit(":", 1)[0]).name, name))
    return symbols


def find_violations(nm, elf, objects, rules):
    """Return (raw symbol name, place, message) for every broken rule."""
    elf_symbols = read_elf_symbols(nm, elf)
    if not elf_symbols:
        raise ValueError(f"no symbols found in {elf}")

    violations = [(name, "", message)
                  for regex, message in rules
                  for name in elf_symbols if re.search(regex, name)]

    handler_regex, handler_message = HANDLER_RULE
    violations += [(name, f" in {file_name}", handler_message)
                   for file_name, name in read_object_symbols(nm, objects)
                   if re.search(handler_regex, name)]
    return violations


def main():
    parser = argparse.ArgumentParser(description="Check a firmware image for forbidden symbols.")
    parser.add_argument("--skip-optimized-rules", action="store_true")
    parser.add_argument("nm", type=Path)
    parser.add_argument("elf", type=Path)
    parser.add_argument("objects", nargs="*")
    args = parser.parse_args()

    rules = RULES if args.skip_optimized_rules else RULES + OPTIMIZED_RULES

    try:
        violations = find_violations(args.nm, args.elf, args.objects, rules)
        if violations:
            # c++filt lies next to nm and has the same prefix and extension
            cxxfilt = args.nm.with_name(re.sub(r"nm(\.exe)?$", r"c++filt\1", args.nm.name))
            demangled = run_tool(cxxfilt, *(name for name, _, _ in violations))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        # An image that could not be checked must not pass as a good one
        args.elf.unlink(missing_ok=True)
        print(f"Symbol check could not run: {error}", file=sys.stderr)
        return 1

    if violations:
        for name, (_, place, message) in zip(demangled, violations):
            print(f"FORBIDDEN SYMBOL: {name}{place}", file=sys.stderr)
            print(f"    -> {message}", file=sys.stderr)

        # Remove the image so the next build cannot treat it as up to date
        args.elf.unlink(missing_ok=True)
        print(f"Forbidden symbols found in {args.elf.name}, see the map file for who pulls them in.", file=sys.stderr)
        return 1

    print(f"Symbol check OK: {args.elf.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

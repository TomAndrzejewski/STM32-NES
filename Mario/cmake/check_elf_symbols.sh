#!/usr/bin/env bash
#
# Fails the build when the linked firmware contains symbols of C++ runtime
# features that must not be used on this MCU.
#
# Usage: check_elf_symbols.sh <path to nm> <path to elf> [object files...]
#
# Object files are checked for interrupt handlers with C++ names, because such
# a handler is never referenced and may be removed from the elf by the linker.

set -euo pipefail

NM="$1"
ELF="$2"
shift 2
OBJECTS=("$@")

HANDLER_REGEX='^_Z[0-9]+[A-Za-z0-9_]*Handler'
HANDLER_MESSAGE='interrupt handler with a C++ (mangled) name never reaches the vector table: declare it extern "C"'

# Each rule: "<regex on raw (mangled) symbol name>|<message>"
RULES=(
    '^(malloc|calloc|realloc|free|_malloc_r|_calloc_r|_realloc_r|_free_r|_sbrk|_sbrk_r)$|heap allocation: use fixed-size storage instead'
    '^(__cxa_throw|__cxa_allocate_exception|__cxa_begin_catch|__cxa_rethrow|__gxx_personality_v0)$|exception machinery pulled in'
    '^(_Unwind_|__aeabi_unwind_cpp_pr)|exception unwinder pulled in'
    '^_ZSt[0-9]+__throw_|library function that throws (e.g. at(), value(), container overflow): use a non-throwing alternative'
    '^_ZSt9terminatev$|std::terminate pulled in: some library code can throw'
    '^abort$|abort() pulled in: the MCU would silently hang in _exit (e.g. std::expected::value() on error)'
    '^_GLOBAL__sub_I_|code runs before main(): a global/static object needs a constexpr constructor (use constinit)'
    '^(__aeabi_atexit|__cxa_atexit|atexit|__register_exitproc)$|global/static object with a destructor registered at exit: make it trivially destructible'
    '^__cxa_guard_(acquire|release|abort)$|thread-safe guard of a function-local static'
    '^_ZT[IS]|RTTI type info pulled in'
    "${HANDLER_REGEX}|${HANDLER_MESSAGE}"
)

# Raw and demangled names, line by line in the same order
mapfile -t RAW < <("$NM" "$ELF" | awk '{ print $NF }')
mapfile -t DEMANGLED < <("$NM" -C "$ELF" | sed -E 's/^ *([0-9a-fA-F]+ )?[A-Za-z] //')

failed=0

for rule in "${RULES[@]}"; do
    regex="${rule%|*}"
    message="${rule##*|}"

    for i in "${!RAW[@]}"; do
        if [[ "${RAW[$i]}" =~ $regex ]]; then
            echo "FORBIDDEN SYMBOL: ${DEMANGLED[$i]}" >&2
            echo "    -> ${message}" >&2
            failed=1
        fi
    done
done

for obj in "${OBJECTS[@]}"; do
    while read -r name; do
        if [[ "$name" =~ $HANDLER_REGEX ]]; then
            echo "FORBIDDEN SYMBOL: $(echo "$name" | "${NM%nm}c++filt") in $(basename "$obj")" >&2
            echo "    -> ${HANDLER_MESSAGE}" >&2
            failed=1
        fi
    done < <("$NM" --defined-only "$obj" | awk '{ print $NF }')
done

if [[ $failed -ne 0 ]]; then
    # Remove the image so the next build cannot treat it as up to date
    rm -f "$ELF"
    echo "Forbidden symbols found in $(basename "$ELF"), see the map file for who pulls them in." >&2
    exit 1
fi

echo "Symbol check OK: $(basename "$ELF")"

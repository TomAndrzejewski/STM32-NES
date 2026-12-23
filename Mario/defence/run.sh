#!/usr/bin/env bash
#
# Builds every defence test and checks that each defence reacts as expected:
# a test with "EXPECT: BUILD_OK" must build, any other test must fail
# with a build output matching its EXPECT regex.
#
# Usage (from Mario/): defence/run.sh [D|R]   (D = Debug, R = Release, default R)
# The build directory has to be configured first with ./ctarget.sh.

set -uo pipefail

BUILD_TYPE="${1:-R}"

if [ "${BUILD_TYPE}" = "D" ]; then
    BUILD_PATH="build/Debug"
else
    BUILD_PATH="build/Release"
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
LOG_DIR="${BUILD_PATH}/defence_logs"
mkdir -p "${LOG_DIR}"

# Pick up newly added test files
cmake "${BUILD_PATH}" > /dev/null || exit 1

passed=0
failed=0

for test_file in "${SCRIPT_DIR}"/tests/*.cpp; do
    name="$(basename "${test_file}" .cpp)"
    defence="$(sed -n 's|^// DEFENCE: ||p' "${test_file}")"
    expect="$(sed -n 's|^// EXPECT: ||p' "${test_file}")"
    log="${LOG_DIR}/${name}.log"

    # Every test is rebuilt from scratch so the result never comes from a previous run
    cmake --build "${BUILD_PATH}" --target "defence_${name}" -- -t clean > /dev/null 2>&1
    cmake --build "${BUILD_PATH}" --target "defence_${name}" > "${log}" 2>&1
    build_rc=$?

    if [ "${expect}" = "BUILD_OK" ]; then
        [ ${build_rc} -eq 0 ] && ok=1 || ok=0
    else
        [ ${build_rc} -ne 0 ] && grep -Eq -- "${expect}" "${log}" && ok=1 || ok=0
    fi

    if [ ${ok} -eq 1 ]; then
        printf "PASS  %-24s %s\n" "${name}" "${defence}"
        passed=$((passed + 1))
    else
        printf "FAIL  %-24s %s\n      expected: %s\n      log: %s\n" "${name}" "${defence}" "${expect}" "${log}"
        failed=$((failed + 1))
    fi
done

echo
echo "Defence tests: ${passed} passed, ${failed} failed"
[ ${failed} -eq 0 ]

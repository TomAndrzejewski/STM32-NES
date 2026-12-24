#!/usr/bin/env bash
#
# Builds every defence test and checks that each defence reacts as expected:
# a test with "EXPECT: BUILD_OK" must build, any other test must fail
# with a build output matching its EXPECT regex.
#
# Usage (from Mario/): defence/run.sh [D|R|DR]   (D = Debug, R = Release, default DR = both)
# The build directories have to be configured first with ./ctarget.sh.

set -uo pipefail

CONFIGS="${1:-DR}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

passed=0
failed=0

run_config() {
    local build_type="$1"
    local build_path

    if [ "${build_type}" = "D" ]; then
        build_path="build/Debug"
    else
        build_path="build/Release"
    fi

    local log_dir="${build_path}/defence_logs"
    mkdir -p "${log_dir}"

    echo "=== ${build_path}"

    # Pick up newly added test files
    cmake "${build_path}" > /dev/null || exit 1

    for test_file in "${SCRIPT_DIR}"/tests/*.cpp; do
        local name defence expect log build_rc ok
        name="$(basename "${test_file}" .cpp)"
        defence="$(sed -n 's|^// DEFENCE: ||p' "${test_file}")"
        expect="$(sed -n 's|^// EXPECT: ||p' "${test_file}")"
        log="${log_dir}/${name}.log"

        # Every test is rebuilt from scratch so the result never comes from a previous run
        cmake --build "${build_path}" --target "defence_${name}" -- -t clean > /dev/null 2>&1
        cmake --build "${build_path}" --target "defence_${name}" > "${log}" 2>&1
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
}

[[ "${CONFIGS}" == *D* ]] && run_config D
[[ "${CONFIGS}" == *R* ]] && run_config R

echo
echo "Defence tests: ${passed} passed, ${failed} failed"
[ ${failed} -eq 0 ]

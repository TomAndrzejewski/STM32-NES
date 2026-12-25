#!/usr/bin/env python3
"""Build every defence test and check that each defence reacts as expected.

A test with "EXPECT: BUILD_OK" must build, any other test must fail
with a build output matching its EXPECT regex.

Usage: python defence/run.py [Debug] [Release]   (default: both)
The configurations have to be configured first, e.g. cmake --preset Debug
"""

import argparse
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

PROJECT_DIR = Path(__file__).resolve().parent.parent
TESTS_DIR = PROJECT_DIR / "defence" / "tests"
CONFIGS = ["Debug", "Release"]


def run_cmake(*args):
    """Run CMake and return its exit code with the whole output."""
    result = subprocess.run(["cmake", *map(str, args)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            encoding="utf-8", errors="replace")
    return result.returncode, result.stdout


def read_tag(source, tag):
    """Return the value of a "// TAG: value" header line of a test."""
    match = re.search(rf"^// {tag}: (.*)$", source, re.MULTILINE)
    return match.group(1).strip() if match else None


def run_test(build_dir, test_file):
    """Build one test from scratch and return (passed, report)."""
    name = test_file.stem
    source = test_file.read_text(encoding="utf-8")
    defence, expect = read_tag(source, "DEFENCE"), read_tag(source, "EXPECT")
    if not expect:
        return False, f"FAIL  {name:<24} no EXPECT line in the header"

    # Every test is rebuilt from scratch so the result never comes from a previous run
    target = f"defence_{name}"
    run_cmake("--build", build_dir, "--target", target, "--", "-t", "clean")
    exit_code, output = run_cmake("--build", build_dir, "--target", target)

    log = build_dir / "defence_logs" / f"{name}.log"
    log.write_text(output, encoding="utf-8")

    if expect == "BUILD_OK":
        passed = exit_code == 0
    else:
        passed = exit_code != 0 and re.search(expect, output) is not None

    if passed:
        return True, f"PASS  {name:<24} {defence}"
    return False, f"FAIL  {name:<24} {defence}\n      expected: {expect}\n      log: {log}"


def run_config(config):
    """Run all tests in one configuration and return (passed, report) of each."""
    build_dir = PROJECT_DIR / "build" / config
    if not (build_dir / "CMakeCache.txt").exists():
        return [(False, f"FAIL  {config} is not configured, run: cmake --preset {config}")]

    # Pick up newly added test files
    exit_code, output = run_cmake(build_dir)
    if exit_code != 0:
        return [(False, f"FAIL  {config} could not be configured:\n{output}")]

    (build_dir / "defence_logs").mkdir(exist_ok=True)
    return [run_test(build_dir, test_file) for test_file in sorted(TESTS_DIR.glob("*.cpp"))]


def main():
    parser = argparse.ArgumentParser(description="Run the defence tests.")
    parser.add_argument("configs", nargs="*", metavar="Debug|Release", help="default: both")
    args = parser.parse_args()

    unknown = [config for config in args.configs if config not in CONFIGS]
    if unknown:
        parser.error(f"unknown configuration: {', '.join(unknown)}")
    configs = args.configs or CONFIGS

    # Configurations have separate build directories, so they can run side by side
    results = []
    with ThreadPoolExecutor() as executor:
        for config, config_results in zip(configs, executor.map(run_config, configs)):
            print(f"=== {config}")
            for _, report in config_results:
                print(report)
            results += config_results

    failed = sum(not passed for passed, _ in results)
    print(f"\nDefence tests: {len(results) - failed} passed, {failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

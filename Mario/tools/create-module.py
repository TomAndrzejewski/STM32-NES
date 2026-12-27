#!/usr/bin/env python3
"""Create <Module>.h and <Module>.cpp skeletons of a C++ namespace module, following CLAUDE.md.

Usage: python tools/create-module.py <layer> <ModuleName> [-f]
  layer:      common | drivers | game | platform
  ModuleName: e.g. BatteryControl (file names and the namespace are derived from it)
  -f:         overwrite existing files
"""

import argparse
import re
import sys
from pathlib import Path

SOURCES_DIR = Path(__file__).resolve().parents[1] / "sources"
LAYERS = ["common", "drivers", "game", "platform"]

HEADER_TEMPLATE = """\
#pragma once

namespace @MODULE@ {



} // namespace @MODULE@
"""

SOURCE_TEMPLATE = """\
#include "@MODULE@.h"

#include "CppStrict.h"


//----------------
// PRIVATE TYPES AND VARIABLES
//----------------
namespace {

} // namespace


//----------------
// PRIVATE FUNCTION PROTOTYPES
//----------------
namespace {

} // namespace


//----------------
// PUBLIC FUNCTIONS
//----------------


//----------------
// PRIVATE FUNCTIONS
//----------------
namespace {

} // namespace
"""


def main():
    parser = argparse.ArgumentParser(description="Create a skeleton of a C++ namespace module.")
    parser.add_argument("layer", choices=LAYERS)
    parser.add_argument("module", help="PascalCase, single _ only between acronyms")
    parser.add_argument("-f", "--force", action="store_true", help="overwrite existing files")
    args = parser.parse_args()

    if not re.fullmatch(r"[A-Z][A-Za-z0-9_]*", args.module) or "__" in args.module:
        parser.error(f"invalid module name: {args.module} "
                     "(PascalCase, must start with an uppercase letter, single _ only between acronyms)")

    files = {
        SOURCES_DIR / args.layer / "inc" / f"{args.module}.h": HEADER_TEMPLATE,
        SOURCES_DIR / args.layer / "src" / f"{args.module}.cpp": SOURCE_TEMPLATE,
    }

    # Refuse to overwrite existing files unless forced
    existing = [path for path in files if path.exists()]
    if existing and not args.force:
        print(f"File exists: {existing[0]} (use -f to overwrite)", file=sys.stderr)
        return 1

    for path, text in files.items():
        text = text.replace("@MODULE@", args.module)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode("utf-8"))
        print(f"Created: {path}")

    print("Configure again so CMake picks up the new .cpp file: cmake --preset Debug")
    return 0


if __name__ == "__main__":
    sys.exit(main())

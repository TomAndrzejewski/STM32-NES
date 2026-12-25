#!/usr/bin/env python3
"""Create <Module>.h and <Module>.cpp skeletons of a C++ namespace module, following CLAUDE.md.

Usage: python cmodule.py <layer> <ModuleName> [-f]
  layer:      app | common | drivers | game | platform | thirdparty
  ModuleName: e.g. BatteryControl (file names and the namespace are derived from it)
  -f:         overwrite existing files
"""

import argparse
import getpass
import re
import sys
from datetime import date
from pathlib import Path

SOURCES_DIR = Path(__file__).resolve().parent / "sources"
LAYERS = ["app", "common", "drivers", "game", "platform", "thirdparty"]
MONTHS = ["sty", "lut", "mar", "kwi", "maj", "cze", "lip", "sie", "wrz", "paz", "lis", "gru"]

HEADER_TEMPLATE = """\
/*
 * @MODULE@.h
 *
 *  Created on: @DATE@
 *      Author: @AUTHOR@
 */

#pragma once

namespace @MODULE@ {



} // namespace @MODULE@
"""

SOURCE_TEMPLATE = """\
/*
 * @MODULE@.cpp
 *
 *  Created on: @DATE@
 *      Author: @AUTHOR@
 */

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

    # Header date in the same format as the existing files, e.g. "27 paz 2026"
    today = date.today()
    values = {
        "@MODULE@": args.module,
        "@DATE@": f"{today.day} {MONTHS[today.month - 1]} {today.year}",
        "@AUTHOR@": getpass.getuser(),
    }

    for path, text in files.items():
        for placeholder, value in values.items():
            text = text.replace(placeholder, value)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode("utf-8"))
        print(f"Created: {path}")

    print("Configure again so CMake picks up the new .cpp file: cmake --preset Debug")
    return 0


if __name__ == "__main__":
    sys.exit(main())

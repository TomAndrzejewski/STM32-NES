#!/usr/bin/env bash

# Creates <Module>.h and <Module>.cpp skeletons of a C++ namespace module, following CLAUDE.md.
# Usage: ./cmodule.sh <layer> <ModuleName> [-f]
#   layer:      app | common | drivers | game | platform | thirdparty
#   ModuleName: e.g. BatteryControl (file names and the namespace are derived from it)
#   -f:         overwrite existing files

LAYER="${1}"
MODULE="${2}"
FORCE="${3}"

if [ -z "${LAYER}" ] || [ -z "${MODULE}" ]; then
    echo "Usage: $0 <app|common|drivers|game|platform|thirdparty> <ModuleName> [-f]"
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
LAYER_DIR="${SCRIPT_DIR}/sources/${LAYER}"

if [ ! -d "${LAYER_DIR}" ]; then
    echo "Unknown layer: ${LAYER} (no directory ${LAYER_DIR})"
    exit 1
fi

if ! [[ "${MODULE}" =~ ^[A-Z][A-Za-z0-9_]*$ ]] || [[ "${MODULE}" == *__* ]]; then
    echo "Invalid module name: ${MODULE} (PascalCase, must start with an uppercase letter, single _ only between acronyms)"
    exit 1
fi

H_FILE="${LAYER_DIR}/inc/${MODULE}.h"
CPP_FILE="${LAYER_DIR}/src/${MODULE}.cpp"

# Refuse to overwrite existing files unless forced
if [ "${FORCE}" != "-f" ]; then
    for f in "${H_FILE}" "${CPP_FILE}"; do
        if [ -e "${f}" ]; then
            echo "File exists: ${f} (use -f to overwrite)"
            exit 1
        fi
    done
fi

# Header date in the same format as the existing files, e.g. "27 paz 2026"
MONTHS=(sty lut mar kwi maj cze lip sie wrz paz lis gru)
DATE="$(date +%-d) ${MONTHS[$(( $(date +%-m) - 1 ))]} $(date +%Y)"
AUTHOR="${USER:-$(whoami)}"

mkdir -p "${LAYER_DIR}/inc" "${LAYER_DIR}/src"

cat > "${H_FILE}" << EOF
/*
 * ${MODULE}.h
 *
 *  Created on: ${DATE}
 *      Author: ${AUTHOR}
 */

#pragma once

namespace ${MODULE} {



} // namespace ${MODULE}
EOF

cat > "${CPP_FILE}" << EOF
/*
 * ${MODULE}.cpp
 *
 *  Created on: ${DATE}
 *      Author: ${AUTHOR}
 */

#include "${MODULE}.h"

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
EOF

echo "Created: ${H_FILE}"
echo "Created: ${CPP_FILE}"
echo "Re-run ./ctarget.sh so CMake picks up the new .cpp file."

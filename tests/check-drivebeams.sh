#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${CLEAN_DEV_BUILDS:-${TMPDIR:-/tmp}}/pearl-drivebeams.XXXXXXXX")
trap 'rm -f "$out/test" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc \
    tests/DriveBeamsTest.cpp src/Vehicles.cpp src/Motion.cpp -o "$out/test"
"$out/test"

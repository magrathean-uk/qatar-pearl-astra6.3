#!/bin/bash
# Portable road and driver check, from a staged checkout with assets/pearl.map.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${CLEAN_DEV_BUILDS:-${TMPDIR:-/tmp}}/pearl-medinacycle.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
# The test includes Motion.cpp to place approaching cars through the private spawn model.
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Werror -Isrc -fno-access-control tests/MedinaCycleTest.cpp src/Map.cpp -o "$out/check"
"$out/check"

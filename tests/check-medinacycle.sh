#!/bin/bash
# Portable road and driver check, from a staged checkout with assets/pearl.map.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${CLEAN_DEV_BUILDS:-${TMPDIR:-/tmp}}/pearl-medinacycle.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror -Isrc tests/MedinaCycleTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check"
"$out/check"

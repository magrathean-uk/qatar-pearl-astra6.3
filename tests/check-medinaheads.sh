#!/bin/bash
# Street 181 crossroads signal heads (docs/MedinaHeads.md). Portable C++20; lane: test (Linux). Run from a checkout
# with assets/pearl.map. Uses src/MedinaCycle.hpp for the phase checks when it is present.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${CLEAN_DEV_BUILDS:-${TMPDIR:-/tmp}}/pearl-medinaheads.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror -Isrc tests/MedinaHeadsTest.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check" assets/pearl.map

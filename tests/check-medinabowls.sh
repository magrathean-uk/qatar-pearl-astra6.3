#!/bin/bash
# Medina Centrale bowl trees: guard, budget and clearance on the real map. Portable C++23; lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-medinabowls.XXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Werror -Isrc tests/MedinaBowlsTest.cpp \
    src/Landscape*.cpp src/Terrain.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check" assets/pearl.map

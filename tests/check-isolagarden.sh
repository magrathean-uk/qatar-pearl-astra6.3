#!/bin/bash
# Isola Dana gardens (src/IsolaGarden.hpp through buildLandscape) on the real map. Portable C++26; lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pearl-isolagarden-test.$$"
trap 'rm -f "$out"' EXIT
${CXX:-c++} -std=c++26 -O2 -Wall -Wextra -Isrc tests/IsolaGardenTest.cpp src/Landscape*.cpp src/Map.cpp -o "$out"
"$out" assets/pearl.map

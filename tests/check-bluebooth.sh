#!/bin/bash
# Twin Abraj booth checks (template shape, materials, normals, footprint, budgets, determinism, world handedness).
# Portable C++26; lane: test (Linux). Run from anywhere; builds into TMPDIR.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pearl-bluebooth-test.$$"
trap 'rm -f "$out"' EXIT
hooked=""
grep -q '#include "BlueBooth.hpp"' src/SignsModels.cpp && hooked="-DBLUEBOOTH_HOOKED"
${CXX:-c++} -std=c++26 -O2 -Wall -Wextra -Isrc $hooked tests/BlueBoothTest.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Map.cpp -o "$out"
"$out" assets/pearl.map

#!/bin/bash
# Landscape layer checks (templates, atlas UV rule, budgets, placement on the real map). Portable C++26; lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pearl-landscape-test.$$"
trap 'rm -f "$out"' EXIT
${CXX:-c++} -std=c++26 -O2 -Wall -Wextra -Isrc tests/LandscapeTest.cpp src/Landscape*.cpp src/Map.cpp src/Motion.cpp -o "$out"
"$out" assets/pearl.map

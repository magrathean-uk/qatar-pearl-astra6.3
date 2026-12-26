#!/bin/bash
# Canopy checks (tree and palm shape at eye level: clear trunks, broken crowns, seasonal tint, LOD agreement, fan palms).
# Portable C++26, templates only; lane: test (Linux), about 2 s.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pearl-canopy-test.$$"
trap 'rm -f "$out"' EXIT
${CXX:-c++} -std=c++26 -O2 -Wall -Wextra -Isrc tests/CanopyTest.cpp src/LandscapePlants.cpp -o "$out"
"$out"

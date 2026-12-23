#!/bin/bash
# Signs layer checks (atlas file and rects, templates, UV rule, placements on the real map). Portable C++20; lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pearl-signs-test.$$"
trap 'rm -f "$out"' EXIT
${CXX:-c++} -std=c++23 -O2 -Wall -Wextra -Isrc tests/SignsTest.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Map.cpp -o "$out"
"$out" assets/pearl.map

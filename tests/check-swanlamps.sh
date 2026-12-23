#!/bin/bash
# Swan-neck street lamps and gateway poles (src/LandscapeFurniture.cpp): every template is one joined piece, so no spike,
# scroll or fitting floats beside the pole. Portable C++23; lane: test (Linux). See docs/Landscape.md.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-swanlamps.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/SwanLampsTest.cpp src/Landscape*.cpp src/Roads.cpp src/Map.cpp -o "$out/swanlamps-test"
"$out/swanlamps-test"

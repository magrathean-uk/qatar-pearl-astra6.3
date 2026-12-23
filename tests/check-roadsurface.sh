#!/bin/bash
# The asphalt that Roads draws counts as road for the car, at every end of a mapped road. Portable C++20; lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-roadsurface.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/RoadSurfaceTest.cpp src/Map.cpp src/Motion.cpp src/Roads.cpp -o "$out/check"
"$out/check"

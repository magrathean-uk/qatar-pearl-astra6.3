#!/bin/bash
# Roadside fixtures -> player contact on the real map (Landscape + Signs through src/WorldObstacles.hpp). Portable C++20; lane: test (Linux).
# Extra args go to the binary: bash tests/check-fixtures.sh 300 [compare]
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-fixtures.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/FixturesTest.cpp src/Motion.cpp src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp -o "$out/fixtures-test"
"$out/fixtures-test" "$@"

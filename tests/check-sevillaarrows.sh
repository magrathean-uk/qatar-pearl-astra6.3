#!/bin/bash
# Portable check of the two lane arrows past the Street 181 box (docs/SevillaArrows.md), with a renamed-way control.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-sevillaarrows.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Isrc tests/SevillaArrowsTest.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check" assets/pearl.map

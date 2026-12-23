#!/bin/bash
# Traffic entering an occupied merge and a three-way wait on a bend, on hands-free drives of 165 to 580 s from keys 2,
# 4 and 3: no hits, no long stop, and a minimum distance for each drive (tests/TrafficSpacingTest.cpp).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-crossflow.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/TrafficSpacingTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check"
"$out/check"

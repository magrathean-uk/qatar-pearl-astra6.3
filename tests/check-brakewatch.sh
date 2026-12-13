#!/bin/bash
# Bodies hidden between corridor samples on tight bends (docs/BrakeWatch.md).
# Portable C++20; lane: test (Linux). Pure geometry, then the key 3 replay
# to 514 s in which car 641 stopped from 0.446 m/s in one tick at 8c720ea.
# --pure runs the geometry alone; crossflow runs the TrafficSpacingTest drives.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-brakewatch.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/BrakeWatchTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check"
"$out/check" "$@"

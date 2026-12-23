#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-drivenwalls.XXXXXXXX")
trap 'rm -f "$out/walls"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/DrivenWallsTest.cpp \
  src/Roads.cpp src/Motion.cpp src/Map.cpp -o "$out/walls"
"$out/walls"

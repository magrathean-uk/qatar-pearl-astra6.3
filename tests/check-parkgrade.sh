#!/bin/bash
# Street 201 approach and driveway on the shipped map. Linux test lane.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-parkgrade.XXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc tests/ParkGradeTest.cpp \
  src/Terrain.cpp src/Roads.cpp src/Landscape*.cpp src/Map.cpp -o "$out/check"
"$out/check" "$@"

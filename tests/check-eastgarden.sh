#!/bin/bash
# Linux test lane. Optional --fixtures checks Landscape, Signs and parked cars.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-eastgarden.XXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
extra=()
if [[ ${1:-} == --fixtures ]]; then
  extra=(-DEAST_GARDEN_FIXTURES src/Landscape*.cpp src/Motion.cpp src/Signs.cpp src/SignsModels.cpp)
fi
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc tests/EastGardenTest.cpp \
  src/Terrain.cpp src/Map.cpp src/Roads.cpp "${extra[@]}" -o "$out/check"
"$out/check"

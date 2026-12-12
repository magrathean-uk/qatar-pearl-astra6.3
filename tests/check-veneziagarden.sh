#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp "${TMPDIR:-/tmp}/pearl-veneziagarden.XXXXXX")
trap 'rm -f "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Isrc \
  tests/VeneziaGardenTest.cpp src/Map.cpp src/Landscape*.cpp src/Terrain.cpp src/Roads.cpp \
  src/Signs.cpp src/SignsModels.cpp -o "$out"
"$out"

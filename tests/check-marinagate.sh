#!/bin/bash
# Focused Linux checks for the entrance at Street 201.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp "${TMPDIR:-/tmp}/pearl-marinagate.XXXXXX")
trap 'rm -f "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc \
  tests/MarinaGateTest.cpp src/Map.cpp src/Roads.cpp src/Terrain.cpp \
  src/Signs.cpp src/SignsModels.cpp src/Districts.cpp -o "$out"
"$out"

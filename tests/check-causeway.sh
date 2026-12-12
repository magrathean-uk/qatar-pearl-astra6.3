#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-causeway.XXXXXXXX")
trap 'rm -f "$out/causeway"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/CausewayTest.cpp \
  src/Motion.cpp src/Map.cpp src/Roads.cpp src/Landmarks.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp -o "$out/causeway"
"$out/causeway"

#!/bin/bash
# Street 201, second crossing. Portable C++26.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-parkmarker.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc tests/ParkMarkerTest.cpp \
  src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check"

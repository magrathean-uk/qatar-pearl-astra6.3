#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-arrivaldrive.XXXXXXXX")
trap 'rm -f "$out/arrival"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc tests/ArrivalDriveTest.cpp \
  src/Motion.cpp src/Map.cpp src/Roads.cpp src/Landmarks.cpp src/Landscape*.cpp \
  src/Signs.cpp src/SignsModels.cpp -o "$out/arrival"
"$out/arrival"

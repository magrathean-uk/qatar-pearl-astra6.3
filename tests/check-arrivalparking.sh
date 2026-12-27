#!/bin/bash
# Portable C++26. If staged alongside RegisPodium, check its actual pavers and planting too.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-arrivalparking.XXXXXXXX")
trap 'rm -f "$out/parking"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc tests/ArrivalParkingTest.cpp \
  src/Map.cpp src/Motion.cpp src/Vehicles.cpp src/Roads.cpp -o "$out/parking"
"$out/parking"

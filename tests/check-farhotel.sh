#!/bin/bash
# Al Qassar resorts in the far coast tiles. Discovered by tests/run.sh.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-farhotel.XXXXXX")"
trap 'rm -f "$out/farhotel" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Isrc \
    tests/FarHotelTest.cpp src/Terrain.cpp src/Roads.cpp src/Map.cpp -o "$out/farhotel"
"$out/farhotel"

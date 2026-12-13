#!/bin/bash
# Teatro Palazzo 4 parking attendant on the real map with roads, districts and landscape (portable C++20, Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-teatroattendant.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/attendant"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/Map.cpp src/Roads.cpp src/Terrain.cpp src/Districts.cpp src/Signs{,Models}.cpp \
  src/Landscape*.cpp src/StreetLife{,Models}.cpp tests/TeatroAttendantTest.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/attendant"
"$out/attendant"

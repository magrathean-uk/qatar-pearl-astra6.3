#!/bin/bash
# Marina Quartier, Street 201. Real map and neighbouring geometry on Linux.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marinastaff.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/staff"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/Map.cpp src/Roads.cpp src/Terrain.cpp src/Signs{,Models}.cpp \
  src/Landscape*.cpp src/StreetLife{,Models}.cpp tests/MarinaStaffTest.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/staff"
"$out/staff"

#!/bin/bash
# Street 100 park edge after the Viva Bahriya water garden (docs/ParkDates.md). Portable C++23, Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-parkdates.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/test"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Terrain,Roads,Motion,Signs,SignsModels}.cpp src/Landscape*.cpp tests/ParkDatesTest.cpp |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/test"
"$out/test" assets/pearl.map

#!/bin/bash
# Portable Street 110 work site and the complete J drive on the supplied map.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marsacrew.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/crew"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/Map.cpp src/Roads.cpp src/Motion.cpp src/Landscape*.cpp src/StreetLife*.cpp tests/MarsaCrewTest.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/crew"
"$out/crew"

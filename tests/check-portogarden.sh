#!/bin/bash
# Survey the Porto Arabia entrance against the real map, terrain and paving.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-portogarden.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/test"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Terrain,Roads}.cpp src/Landscape*.cpp tests/PortoGardenTest.cpp |
  xargs -P 2 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/test"
"$out/test"

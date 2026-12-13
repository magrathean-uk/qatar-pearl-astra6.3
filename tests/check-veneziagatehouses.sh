#!/bin/bash
# The Corso turn, the surveyed gatehouses and the player's actual contact bodies.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-veneziagatehouses.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Motion,Roads,Terrain,Signs,SignsModels}.cpp src/Landscape*.cpp tests/VeneziaGatehousesTest.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"

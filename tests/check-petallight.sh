#!/bin/bash
# Gateway divider petal tags, placement and distance bands. Portable Linux lane.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-petallight.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/Landscape*.cpp src/Map.cpp tests/PetalLightTest.cpp |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check" assets/pearl.map

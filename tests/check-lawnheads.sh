#!/bin/bash
# Street 201 east lawn: chain openings and sprinkler heads on the real map (portable C++23, Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-lawnheads.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/StreetLife.cpp src/StreetLifeModels.cpp src/Roads.cpp src/Terrain.cpp src/Map.cpp tests/LawnHeadsTest.cpp |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"

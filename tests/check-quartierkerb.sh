#!/bin/bash
# Both Marina Quartier entrances, using the actual near road and terrain meshes.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-quartierkerb.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/kerb"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/Map.cpp src/Roads.cpp src/Terrain.cpp tests/QuartierKerbTest.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/kerb"
"$out/kerb"

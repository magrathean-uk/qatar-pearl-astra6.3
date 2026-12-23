#!/bin/bash
# Drive 23 outdoor pool in park 1033522181: geometry, budget, TerrainField and fail-closed probes on the real map (Linux lane).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-parkpool.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Roads,Terrain}.cpp tests/ParkPoolTest.cpp |
    xargs -P 2 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check" assets/pearl.map

#!/bin/bash
# Pearl Boulevard divider bloom: colour, mass, cover and continuity of the bed planting (docs/BoulevardGarden.md).
# Portable C++20; lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-boulevardbloom.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/test"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Terrain,Roads}.cpp src/Landscape*.cpp tests/BoulevardBloomTest.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/test"
"$out/test" assets/pearl.map

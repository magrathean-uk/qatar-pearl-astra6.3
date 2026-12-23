#!/bin/bash
# Clipped hedge on the slip 162348033 right-hand lawn against Drive 23 (docs/SlipHedges.md). Portable C++23; lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-sliphedges.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/test"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Terrain,Roads}.cpp src/Landscape*.cpp tests/SlipHedgesTest.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/test"
"$out/test" assets/pearl.map

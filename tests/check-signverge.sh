#!/bin/bash
# Pearl Boulevard right verge on the Floresta approach (docs/SignVerge.md). Portable C++20, Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-signverge.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/test"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Terrain,Roads,Motion,Signs,SignsModels}.cpp src/Landscape*.cpp tests/SignVergeTest.cpp |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/test"
"$out/test" assets/pearl.map

#!/bin/bash
# Viva Bahriya entrance wall beside the east circle (docs/VivaWall.md). Portable C++20, Linux test lane.
# -Werror covers the files this part touches (VivaWall.hpp via Terrain.cpp and the test), not other layers.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-vivawall.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/test"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Terrain,Roads,Motion,Signs,SignsModels}.cpp src/Landscape*.cpp tests/VivaWallTest.cpp |
  xargs -P 3 -n 1 bash -ec 'strict=; case "$1" in src/Terrain.cpp|tests/VivaWallTest.cpp) strict=-Werror;; esac
    "$CXX" -std=c++23 -O1 -Wall -Wextra $strict -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/test"
"$out/test" assets/pearl.map

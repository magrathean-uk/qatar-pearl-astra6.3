#!/bin/bash
# Drive 23 stone frames, measured on the built slip and its garden.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-avenueframes.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/test"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Roads,Terrain,Landmarks}.cpp src/Landscape*.cpp tests/AvenueFramesTest.cpp |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/test"
if [ -n "${AVENUE_VIEW_DIR:-}" ]; then mkdir -p "$AVENUE_VIEW_DIR"; fi
"$out/test"

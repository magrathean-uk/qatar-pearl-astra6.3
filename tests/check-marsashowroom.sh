#!/bin/bash
# Portable projections of the installed gallery on the J approach.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marsashowroom.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
if [[ -n "${MARSASHOWROOM_VIEW_DIR:-}" ]]; then mkdir -p "$MARSASHOWROOM_VIEW_DIR"; fi
export out CXX=${CXX:-c++}
printf '%s\n' tests/MarsaShowroomTest.cpp src/{Map,Districts,Motion,Roads,Terrain}.cpp src/Landscape*.cpp |
    xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"

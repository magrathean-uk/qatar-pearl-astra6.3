#!/bin/bash
# Real-map road and landscape geometry. Portable C++20 on Linux.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-street110.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/street110"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' tests/Street110Test.cpp src/Roads.cpp src/Map.cpp src/Landscape*.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/street110"
"$out/street110"

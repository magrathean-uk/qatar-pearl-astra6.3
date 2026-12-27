#!/bin/bash
# Road-height silhouettes on the shipped map. Linux test tools only (libpng).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-bough.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/Map.cpp src/Landscape*.cpp tests/BoughTest.cpp |
  xargs -n 1 -P 3 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -lpng -o "$out/check"
"$out/check" "$@"

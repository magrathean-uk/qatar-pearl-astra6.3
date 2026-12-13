#!/bin/bash
# Portable headless check of the planted Street 110 approach and its active lanes.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marsapalms.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/palms"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/Motion.cpp src/Landscape*.cpp src/Map.cpp tests/MarsaPalmsTest.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++20 -O2 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/palms"
"$out/palms"

#!/bin/bash
# Portable survey, placement and budget checks on the real clock island.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-clockgarden.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/garden"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Roads,Map}.cpp src/Landscape*.cpp tests/ClockGardenTest.cpp |
  xargs -P 2 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/garden"
"$out/garden"

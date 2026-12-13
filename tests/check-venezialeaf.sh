#!/bin/bash
# Portable survey of the Street 201 ironwork and the paved splitter.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-venezialeaf.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Map,Roads,Terrain}.cpp tests/VeneziaLeafTest.cpp |
  xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"

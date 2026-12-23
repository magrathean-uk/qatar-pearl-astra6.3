#!/bin/bash
# Exact landscape packing on the supplied map, portable C++20.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-landscapepack.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/Landscape*.cpp src/Map.cpp tests/LandscapePackTest.cpp |
  xargs -P 2 -n 1 bash -ec '"$CXX" -std=c++23 -O2 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"

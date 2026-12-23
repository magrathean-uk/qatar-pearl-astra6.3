#!/bin/bash
# Portable C++20. Check the actual ground, arcade, planters and street furniture on Linux.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-debsterrace.XXXXXX")
trap 'rm -f "$out/check" "$out"/*.o; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' tests/DebsTerraceTest.cpp src/{Terrain,Roads,Districts,Landmarks,Map,StreetLife,StreetLifeModels}.cpp src/Landscape*.cpp |
    xargs -P 3 -n 1 bash -ec \
    '"$CXX" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check" assets/pearl.map

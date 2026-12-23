#!/bin/bash
# The dressed standard at the Street 181 mouth (docs/SevillaLamp.md). Portable C++23, Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-sevillalamp.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/test"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
jobs=${HOSTMAN_JOBS:-3}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 4 )); then jobs=4; fi
printf '%s\n' tests/SevillaLampTest.cpp src/{Map,Terrain,Roads,Motion,Signs,SignsModels}.cpp src/Landscape*.cpp |
  xargs -P "$jobs" -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/test"
"$out/test"

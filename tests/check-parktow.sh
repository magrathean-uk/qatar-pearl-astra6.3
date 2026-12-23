#!/bin/bash
# Drive 23, Street 100 Beach Centrale No Parking post with tow plaque. Portable C++20, Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-parktow.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
jobs=${HOSTMAN_JOBS:-3}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 4 )); then jobs=4; fi
printf '%s\n' tests/ParkTowTest.cpp src/{Map,Roads,Terrain,Signs,SignsModels,Motion}.cpp src/Landscape*.cpp |
  xargs -P "$jobs" -n 1 bash -ec '
    "$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"
  ' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"

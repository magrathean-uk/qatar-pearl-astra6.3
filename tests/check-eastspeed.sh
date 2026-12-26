#!/bin/bash
# Drive 23, eastbound 80 / 60 disc, column and pins past the Street 181 box. Portable C++26, Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-eastspeed.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
jobs=${HOSTMAN_JOBS:-3}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 4 )); then jobs=4; fi
printf '%s\n' tests/EastSpeedTest.cpp src/{Map,Roads,Terrain,Signs,SignsModels,Motion}.cpp src/Landscape*.cpp |
  xargs -P "$jobs" -n 1 bash -ec '
    "$CXX" -std=c++26 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"
  ' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"

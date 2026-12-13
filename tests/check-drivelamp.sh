#!/bin/bash
# Diplomatic Club drive bend streetlight seat (src/DriveLamp.hpp, docs/ReturnExit.md). Portable C++20; lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-drivelamp.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 6 )); then jobs=6; fi
export out CXX=${CXX:-c++}
sources=(tests/DriveLampTest.cpp src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++20 -O2 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check" assets/pearl.map

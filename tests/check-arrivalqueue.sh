#!/bin/bash
# Reuse the full J drive, including its route, comfort and 30 s hold checks.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-arrivalqueue.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 4 )); then jobs=4; fi
export out CXX=${CXX:-c++}
sources=(tests/ArrivalDriveTest.cpp src/Motion.cpp src/Map.cpp src/Roads.cpp
         src/Landmarks.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++20 -O3 -fno-math-errno -Wall -Wextra -Isrc -DPEARL_ARRIVAL_QUEUE -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"

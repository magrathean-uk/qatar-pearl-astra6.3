#!/bin/bash
# The through driver queued behind the Cruiser used to hold the crossing
# from 176 s onwards. Keep the full fleet and world contacts in this replay.
set -euo pipefail
cd "$(dirname "$0")/.."
seconds=220
if [[ ${1:-} == --long ]]; then seconds=900; shift; fi
(( $# == 0 )) || exit 2
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-queuetriangle.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 6 )); then jobs=6; fi
export out CXX=${CXX:-c++}
sources=(tests/QueueRecoveryTest.cpp src/Motion.cpp src/Map.cpp src/Landscape*.cpp
         src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++23 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check" --fleet 2 2004 "$seconds"

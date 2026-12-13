#!/bin/bash
# Six waits on the merged map. Build the world and fleet monitor once.
set -euo pipefail
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --long ]]; then exit 2; fi
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-waitrecovery.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check" "$out"/*.log; rmdir "$out"' EXIT
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 6 )); then jobs=6; fi
export out CXX=${CXX:-c++} mode=${1:-}
sources=(tests/WaitRecoveryTest.cpp src/Motion.cpp src/Map.cpp src/Landscape*.cpp
         src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++20 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" "$out"/*.o -o "$out/check"
status=0
printf '%s\n' {0..5} | xargs -n 1 -P "$jobs" bash -ec '
  "$out/check" "$1" ${mode:+"$mode"} > "$out/$1.log"
' _ || status=$?
cat "$out"/*.log
exit "$status"

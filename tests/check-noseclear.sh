#!/bin/bash
# Six stopped queues with the shipped starts, world obstacles and full fleet.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-noseclear.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check" "$out"/*.log; rmdir "$out"' EXIT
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

# Reuse the existing 120 Hz rectangle, contact and 30 s stop checks.
# Keep each first-incident dump together even when drives run concurrently.
status=0
xargs -n 2 -P "$jobs" bash -ec '
  "$out/check" --fleet "$1" "$2" 900 > "$out/$1-$2.log"
' _ <<'DRIVES' || status=$?
8 64
4 2011
4 2026
6 1993
6 2022
6 64
DRIVES
cat "$out"/*.log
exit "$status"

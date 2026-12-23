#!/bin/bash
# Default: focused incidents. --matrix: all 30 drives with world fixtures.
set -euo pipefail
cd "$(dirname "$0")/.."
if (( $# == 0 )); then exec bash tests/check-queue-recovery.sh --pairclear; fi
[[ $# == 1 && $1 == --matrix ]] || exit 2

out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-pairs.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ && $jobs -le 32 ]] || exit 2
export out CXX=${CXX:-c++}
sources=(tests/QueueRecoveryTest.cpp src/Motion.cpp src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++23 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" "$out"/*.o -o "$out/check"
for key in {0..9}; do
  echo "$key 12345 1200"
  echo "$key 451 600"
  echo "$key 3201 600"
done > "$out/drives"

# Keep each failure's debugState intact even with concurrent drives.
result=0
xargs -P "$jobs" -n 3 bash -ec '
  "$out/check" --fleet "$@" > "$out/$1-$2.log"
' _ < "$out/drives" || result=$?
cat "$out"/[0-9]-*.log
exit "$result"

#!/bin/bash
# Medina inner bay box claims on the merged map. See docs/MedinaCapacity.md.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-medinacapacity.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 6 )); then jobs=6; fi
export out CXX=${CXX:-c++}
sources=(src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++23 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" -std=c++23 -O3 -Wall -Wextra -Werror -Isrc -DPEARL_WORLD_MEASURE -fno-access-control -c tests/MedinaCapacityTest.cpp -o "$out/test.o"
"$CXX" "$out"/*.o -o "$out/check"
if (( $# )); then exec "$out/check" "$@"; fi
"$out/check"
"$out/check" natural 2

#!/bin/bash
# Dead-end stubs too short to take a car (docs/LaneSupply.md).
#   bash tests/check-lanesupply.sh           pure decision checks plus a 1100 s full-geometry drive (key 2, seed 3201)
#   bash tests/check-lanesupply.sh --unit    pure decision checks only
#   bash tests/check-lanesupply.sh --full    the drive runs the full 1860 s endurance length
set -euo pipefail
cd "$(dirname "$0")/.."
mode=${1:-}
[[ -z $mode || $mode == --unit || $mode == --full ]] || exit 2
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-lanesupply.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
"$CXX" -std=c++26 -O2 -Wall -Wextra -Werror -Isrc tests/LaneSupplyTest.cpp -o "$out/unit"
"$out/unit"
[[ $mode == --unit ]] && exit 0
# Same build, collisions and 120 Hz steps as tools/measure/endurance.sh. Baseline: the player stood behind a queue at
# x 298.7 z 188.4 from 960 s to the end (car 1295 held for good in front of a 2.9 m dead end).
seconds=1100; [[ $mode == --full ]] && seconds=1860
jobs=${HOSTMAN_JOBS:-3}
sources=(tools/measure/drive.cpp src/Motion.cpp src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp
         src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++26 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" "$out"/*.o -o "$out/drive"
"$out/drive" 2 "$seconds" 1 3201 > "$out/drive.log"
grep '^result ' "$out/drive.log"
awk -v limit=120 '
  $1=="fixture-contacts" {contacts=$2}
  $1=="result" {
    metres=$4; sub(/m$/,"",metres); hits=$6; sub(/-hits$/,"",hits); slow=$8; sub(/s-slow$/,"",slow)
    ok = hits==0 && contacts==0 && slow+0 < limit && metres+0 > 8600
    printf "%s key 2 seed 3201: longest stop %.1f s (limit %d), %s m, hits %s, fixture contacts %s\n", ok ? "PASS" : "FAIL", slow, limit, metres, hits, contacts
    exit ok ? 0 : 1
  }' "$out/drive.log"

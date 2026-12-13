#!/bin/bash
# Merge grid at node 261 (lanes 471/472/1207), real map and 120 Hz Cruiser. See docs/MergeGrid.md.
# Needs the MergeGrid hook in src/Motion.cpp. Unit cases place recorded cars through Motion's private state, hence
# -fno-access-control. Then the two natural drives that stalled at this node (key G seed 3201, key 2 seed 2011,
# density 1, world fixtures as in the gate drives) run with the hold off and on from the same binary.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-mergegrid.XXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 6 )); then jobs=6; fi
sources=(src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++20 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" -std=c++20 -O3 -Wall -Wextra -Isrc -DPEARL_WORLD_MEASURE -fno-access-control -c tests/MergeGridTest.cpp -o "$out/test.o"
"$CXX" "$out"/*.o -o "$out/check"
status=0
"$out/check" || status=1
printf '%s\n' "G 100 3201 off" "G 100 3201 on" "2 170 2011 off" "2 170 2011 on" |
  xargs -P "$jobs" -L 1 bash -c '"$out/check" drive "$@" > "$out/drive-$1-$4.log"' _
cat "$out"/drive-*.log
# Per key: the hold acts, the Cruiser's longest stop shrinks, no Cruiser hits and no touching traffic at the node.
for key in G 2; do
  read -r offStop <<<"$(awk '{print $6}' "$out/drive-$key-off.log")"
  read -r onStop onHits onHolds onGap <<<"$(awk '{print $6, $15, $17, $19}' "$out/drive-$key-on.log")"
  if awk -v a="$onStop" -v b="$offStop" -v h="$onHits" -v n="$onHolds" -v g="$onGap" \
       'BEGIN { exit !(a < b - 5 && h == 0 && n > 0 && g > 0) }'; then
    echo "drive $key: longest stop $offStop s -> $onStop s, holds $onHolds, node min gap $onGap m: pass"
  else
    echo "drive $key: longest stop $offStop s -> $onStop s, hits $onHits, holds $onHolds, node min gap $onGap m: FAIL"
    status=1
  fi
done
exit "$status"

#!/bin/bash
# Merge grid at node 261 (lanes 471/472/1207), real map and 120 Hz Cruiser. See docs/MergeGrid.md.
# Needs the MergeGrid hook in src/Motion.cpp. -fno-access-control: scenes are placed through Motion's private state.
# 1. Unit probes on the recorded key 2 arrangement (hold acts, eight refusals).
# 2. Controlled witnesses through real traffic updates, hold off and on from the same binary: key 2 seed 2011 at 97.25 s
#    (110 on 472 arriving at 82 on 6583) and key G seed 3201 at 31.20 s on this tree (2 on 471 arriving at 50 on 1207).
#    Off must lock (>= 5 s inside the sweep), on must brake, keep clear of the sweep and release >= 5 s sooner.
# 3. Natural drives hold off and on (world fixtures, density 1; key G seed 3201 180 s as gate G, key 2 seed 2011 285 s as
#    check-waitrecovery case 3). On: 0 hits, bodies apart (fleet and node), longest stop <= 30 s, distance floor
#    (key 2: 2800 m as check-waitrecovery; G: no shorter than off). Off/on differences are always printed.
set -euo pipefail
cd "$(dirname "$0")/.."
ulimit -v 2600000 2>/dev/null || true
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-mergegrid.XXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 6 )); then jobs=6; fi
limit=()
if command -v timeout > /dev/null; then limit=(timeout 160); fi
export limitCmd="${limit[*]:-}"
sources=(src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++23 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" -std=c++23 -O3 -Wall -Wextra -Isrc -DPEARL_WORLD_MEASURE -fno-access-control -c tests/MergeGridTest.cpp -o "$out/test.o"
"$CXX" "$out"/*.o -o "$out/check"
status=0
${limit[@]+"${limit[@]}"} "$out/check" || status=1
printf '%s\n' "G 180 3201 off" "G 180 3201 on" "2 285 2011 off" "2 285 2011 on" |
  xargs -P "$jobs" -L 1 bash -c '$limitCmd "$out/check" drive "$@" > "$out/drive-$1-$4.log"' _ || status=1
cat "$out"/drive-*.log
# Fields: 6 longest stop, 12 odometer, 15 hits, 17 holds, 19 node gap, 22 fleet gap, 25 node incursion.
for key in G 2; do
  read -r offStop offOdo offHits offNode offFleet offInc <<<"$(awk '{print $6, $12, $15, $19, $22, $25}' "$out/drive-$key-off.log")"
  read -r onStop onOdo onHits onHolds onNode onFleet onInc <<<"$(awk '{print $6, $12, $15, $17, $19, $22, $25}' "$out/drive-$key-on.log")"
  floor=$offOdo; [[ $key == 2 ]] && floor=2800
  printf "drive %s off-on: longest stop %s -> %s s, distance %s -> %s m, node incursion %s -> %s s, fleet gap %s -> %s m, node gap %s -> %s m, hits %s -> %s, holds %s\n" \
    "$key" "$offStop" "$onStop" "$offOdo" "$onOdo" "$offInc" "$onInc" "$offFleet" "$onFleet" "$offNode" "$onNode" "$offHits" "$onHits" "$onHolds"
  if awk -v s="$onStop" -v d="$onOdo" -v f="$floor" -v h="$onHits" -v g="$onNode" -v q="$onFleet" \
       'BEGIN { exit !(s <= 30 && d >= f && h == 0 && g > 0 && q > 0) }'; then
    echo "drive $key on: stop <= 30 s, distance >= $floor m, 0 hits, bodies apart: pass"
  else
    echo "drive $key on: stop <= 30 s, distance >= $floor m, 0 hits, bodies apart: FAIL"
    status=1
  fi
done
exit "$status"

#!/bin/bash
# Queue priority: a give-way target queued behind the subject cannot arrive first. See docs/QueuePriority.md.
# Needs the QueuePriority hook in src/Motion.cpp (job hook.patch). -fno-access-control: the snapshot probes place the
# recorded cars through Motion's private state.
# 1. Snapshot probes (key 2 seed 5762, 280.000 s, Medina fork at 151,-182): the queued follower and a standing car
#    behind it are skipped; refusals: moving car behind, creeping above 0.3 m/s, seam off, free approach, leader past
#    the line, other deck, across, head on, behind, pass, reversing, loop, Cruiser subject, broken chain.
# 2. Natural drive, check-waitrecovery case 4 (key 2 seed 5762, real world and all fixtures, 2800 m by 310 s), seam on
#    and off from the same binary. On must pass; off is the stock control and is reported.
set -euo pipefail
cd "$(dirname "$0")/.."
ulimit -v 2700000 2>/dev/null || true
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-queuepriority.XXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
jobs=${HOSTMAN_JOBS:-3}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 3 )); then jobs=3; fi
limit=()
if command -v timeout > /dev/null; then limit=(timeout 235); fi
export limitCmd="${limit[*]:-}"
sources=(src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Landmarks.cpp)
printf '%s\n' "${sources[@]}" | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++26 -O3 -Isrc -DPEARL_WORLD_MEASURE -c "$1" -o "$out/${1##*/}.o"
' _
printf '%s\n' 1 2 | xargs -n 1 -P "$jobs" bash -ec '
  "$CXX" -std=c++26 -O3 -Wall -Wextra -Isrc -Itests -DPEARL_WORLD_MEASURE -DQP_PART=$1 -fno-access-control \
    -c tests/QueuePriorityTest.cpp -o "$out/part$1.o"
' _
"$CXX" "$out"/*.o -o "$out/check"
status=0
"$out/check" unit || status=1
start=$SECONDS
printf '%s\n' on off | xargs -n 1 -P 2 bash -c '
  t=$SECONDS; rc=0; $limitCmd "$out/check" "$1" > "$out/$1.log" 2>&1 || rc=$?
  echo "exit $rc, $((SECONDS - t)) s wall" >> "$out/$1.log"
' _ || true
cat "$out/on.log" "$out/off.log"
grep -q '^exit 0,' "$out/on.log" || { echo "FAIL: seam on misses case 4"; status=1; }
if grep -q '^exit 0,' "$out/off.log"; then echo "Control: stock passes case 4 on this tree"; else echo "Control: stock fails case 4 (expected)"; fi
echo "Drives $((SECONDS - start)) s wall"
exit "$status"

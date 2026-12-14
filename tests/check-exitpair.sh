#!/bin/bash
# Exit pair (docs/ExitRelease.md): the original start 9 / 3201 fork lock replayed directly from its last state before
# the encounter, in four cells: sources or a copy with only the tightExitConflict call disabled, each with the live
# ConnectorPair resolver on and with its connectorPairOn seam off (--connector-pair-off, only in the two control runs).
# Both off must reproduce the original lock with every original negative check, and ConnectorPair alone must let that
# exact lock form and then clear it (else exit 4, Witness lost). The sources must pass every original guarded check
# with ConnectorPair on and off (else exit 1). Portable, no app.
set -uo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/pearl-exitpair.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 6 )); then jobs=6; fi
export CXX=${CXX:-c++}
call='if (tightExitConflict(c, q, turn, o.acc)) meeting = true;'
[[ $(grep -cF "$call" src/Motion.cpp) == 1 ]] || { echo "Stale proof: the tightExitConflict call moved"; exit 3; }
[[ $(grep -cF 'bool connectorPairOn = true;' src/ConnectorPair.inl) == 1 ]] || { echo "Stale proof: the connectorPairOn seam moved"; exit 3; }
mkdir -p "$work/scratch"
cp -R src "$work/scratch/src"
sed -i.bak 's/if (tightExitConflict(c, q, turn, o.acc)) meeting = true;/if (false \&\& tightExitConflict(c, q, turn, o.acc)) meeting = true;/' "$work/scratch/src/Motion.cpp"
[[ $(grep -c 'if (false && tightExitConflict(c, q, turn, o.acc)) meeting = true;' "$work/scratch/src/Motion.cpp") == 1 ]] || exit 3
cmp -s <(sed 's/false && tightExitConflict/tightExitConflict/' "$work/scratch/src/Motion.cpp") src/Motion.cpp || { echo "Scratch copy differs beyond the call"; exit 3; }
build() {  # source dir, object dir
  mkdir -p "$2"
  local s=$1
  printf '%s\n' tests/ExitPairTest.cpp "$s"/Map.cpp "$s"/Landscape*.cpp "$s"/Signs.cpp "$s"/SignsModels.cpp "$s"/Roads.cpp "$s"/Landmarks.cpp |
    xargs -n 1 -P "$jobs" bash -ec '"$CXX" -std=c++20 -O3 -fno-access-control -I"$1" -Itests -DPEARL_WORLD_MEASURE -c "$3" -o "$2/$(basename "$3").o"' _ "$s" "$2"
  "$CXX" "$2"/*.o -o "$2/check"
}
build src "$work/stock" & a=$!
build "$work/scratch/src" "$work/scratch/obj" & b=$!
wait $a && wait $b || { echo "Build failed"; exit 2; }
lost=0 failed=0
echo "== Negative control: tightExitConflict call disabled, ConnectorPair off"
"$work/scratch/obj/check" --negative --connector-pair-off; rc=$?
if (( rc != 0 )); then echo "Witness lost: the original lock no longer forms without both (exit $rc)"; lost=1; fi
echo "== ConnectorPair alone: tightExitConflict call disabled, ConnectorPair on"
"$work/scratch/obj/check" --negative; rc=$?
if (( rc == 4 )); then echo "Witness lost: the fork lock no longer forms without the check"; lost=1
elif (( rc != 0 )); then echo "ConnectorPair alone did not clear the lock (exit $rc)"; failed=1; fi
echo "== Guarded: sources, ConnectorPair off"
"$work/stock/check" --connector-pair-off || failed=1
echo "== Guarded: sources, ConnectorPair on"
"$work/stock/check" || failed=1
if (( lost )); then exit 4; fi
exit $failed

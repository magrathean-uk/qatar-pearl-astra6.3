#!/bin/bash
# Exit pair (docs/ExitRelease.md): the original start 9 / 3201 fork lock replayed directly from its last state before
# the encounter. The sources must let the pair pass with clearance; a copy with only the tightExitConflict call
# disabled must reproduce the original lock (else exit 4, Witness lost). Portable, no app.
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
echo "== Negative control: sources with only the tightExitConflict call disabled"
"$work/scratch/obj/check" --negative; rc=$?
if (( rc != 0 )); then echo "Witness lost: the original lock no longer forms without the check (exit $rc)"; exit 4; fi
echo "== Guarded: sources"
"$work/stock/check"

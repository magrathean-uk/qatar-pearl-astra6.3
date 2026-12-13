#!/bin/bash
# Exit release proof (docs/ExitRelease.md). A scratch copy of the sources
# without the tightExitConflict call must still reproduce the original
# queue on the incident geometry; the real sources must release it. Then
# the start 7 control is driven on to 170 s under the same checks.
set -uo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/pearl-exitproof.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
jobs=${HOSTMAN_JOBS:-4}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 6 )); then jobs=6; fi
export CXX=${CXX:-c++}
call='if (tightExitConflict(c, q, turn, o.acc)) meeting = true;'
mkdir -p "$work/scratch"
cp -R src "$work/scratch/src"
[[ $(grep -cF "$call" "$work/scratch/src/Motion.cpp") == 1 ]] || { echo "Stale proof: the tightExitConflict call moved"; exit 3; }
sed -i.bak 's/if (tightExitConflict(c, q, turn, o.acc)) meeting = true;/if (false \&\& tightExitConflict(c, q, turn, o.acc)) meeting = true;/' "$work/scratch/src/Motion.cpp"
build() {  # source dir, object dir
  mkdir -p "$2"
  local s=$1
  printf '%s\n' tests/ExitReleaseTest.cpp "$s"/Motion.cpp "$s"/Map.cpp "$s"/Landscape*.cpp "$s"/Signs.cpp \
    "$s"/SignsModels.cpp "$s"/Roads.cpp "$s"/Landmarks.cpp |
    xargs -n 1 -P "$jobs" bash -ec '"$CXX" -std=c++20 -O3 -I"$1" -DPEARL_WORLD_MEASURE -c "$3" -o "$2/${3##*/}.o"' _ "$s" "$2"
  "$CXX" "$2"/*.o -o "$2/check"
}
build src "$work/stock" & a=$!
build "$work/scratch/src" "$work/scratch/obj" & b=$!
wait $a && wait $b || { echo "Build failed"; exit 2; }
echo "Negative control: tightExitConflict call disabled"
"$work/scratch/obj/check" --witness; rc=$?
if (( rc != 1 )); then echo "Witness lost: the incident queue no longer forms without the check (exit $rc)"; exit 4; fi
echo "Sources"
"$work/stock/check" --witness || exit 1
"$work/stock/check" --spillback

#!/bin/bash
# Exit release proof (docs/ExitRelease.md).
# 1. With --adjacent, first the direct control (tests/check-exitpair.sh, which the suite runs on its own): the original
#    start 9 / 3201 fork lock replayed from its exact state at 27.500 s in four cells (with and without the
#    tightExitConflict call, ConnectorPair on and off). Without both the original lock must form; ConnectorPair alone
#    must let it form and clear it (else exit 4, Witness lost); the sources must pass with ConnectorPair on and off.
# 2. World drives, unmodified worlds: the sources must pass --witness (start 9 / 3201 on the incident geometry at 750 m
#    and 1,100 m) and --spillback (start 7 / 3201 to 170 s, 900 m at 120 s, no stop over 30 s).
# 3. The same world drive from the copy without the call is reported, not required to fail: since 3c998bb traffic
#    upstream reaches the fork on other timings and the world no longer forms the queue on its own.
# Exit 1 means only that a world drive missed its limit, because tests/run.sh knows that failure by it.
set -uo pipefail
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --adjacent ]]; then exit 2; fi
if [[ ${1:-} == --adjacent ]]; then
  bash tests/check-exitpair.sh; rc=$?
  case $rc in
    0) ;;
    4) exit 4 ;;
    *) echo "Direct control failed (exit $rc)"; exit 5 ;;
  esac
fi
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
    xargs -n 1 -P "$jobs" bash -ec '"$CXX" -std=c++26 -O3 -I"$1" -DPEARL_WORLD_MEASURE -c "$3" -o "$2/$(basename "$3").o"' _ "$s" "$2"
  "$CXX" "$2"/*.o -o "$2/check"
}
build src "$work/stock" & a=$!
build "$work/scratch/src" "$work/scratch/obj" & b=$!
wait $a && wait $b || { echo "Build failed"; exit 2; }
echo "== World drive without the tightExitConflict call (reported only)"
"$work/scratch/obj/check" --witness; wrc=$?
if (( wrc == 1 )); then echo "WORLD NEGATIVE: the queue still forms on the unmodified world"
elif (( wrc == 0 )); then echo "WORLD NEGATIVE: no queue on the unmodified world; the direct control (check-exitpair.sh) stands in"
else echo "WORLD NEGATIVE: exit $wrc"; exit "$wrc"; fi
echo "== World drives, sources"
ok=0
for drive in --witness --spillback; do
  "$work/stock/check" "$drive"; rc=$?
  if (( rc > 1 )); then echo "World drive $drive did not finish (exit $rc)"; exit "$rc"; fi
  if (( rc == 1 )); then ok=1; fi
done
echo "EXITPROOF: world drives $( (( ok )) && echo FAILED || echo passed)"
exit $ok

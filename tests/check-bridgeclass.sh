#!/bin/bash
# Short-link class of the BridgeWait hold (docs/BridgeWait.md): the key 7 seed
# 12345 drive with every pair and motion limit (was a 112.89 m/s^2 clamp at
# 75.975 s). --adjacent adds the bridge replay with its ordinary-junction
# negative controls (check-bridgewait) and check-routequeue, and with
# NOSECLEAR=1 also check-noseclear. At most 3 compiles at once.
set -uo pipefail
cd "$(dirname "$0")/.."
if (( $# > 1 )) || [[ $# == 1 && $1 != --adjacent ]]; then exit 2; fi
adjacent=${1:-}
export HOSTMAN_JOBS=${HOSTMAN_JOBS:-3}
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-bridgeclass.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
rc=0
if [[ -n $adjacent ]]; then
  echo "== check-bridgewait"; bash tests/check-bridgewait.sh || { echo "check-bridgewait exit $?"; rc=1; }
fi
# The --fleet drive with the motion limits (drive(..., true, true)), as --routequeue runs it.
mkdir -p "$out/t"; cp tests/QueueRecoveryTest.cpp "$out/t/"
sed -i.bak 's/return drive(m, j, true) ? 0 : 1;/return drive(m, j, true, true) ? 0 : 1;/' "$out/t/QueueRecoveryTest.cpp"
"${CXX:-c++}" -std=c++26 -O2 -Isrc "$out/t/QueueRecoveryTest.cpp" src/Motion.cpp src/Map.cpp -o "$out/qr" || exit 2
"$out/qr" --fleet 7 12345 300 > "$out/fleet.txt" 2>&1 & f=$!
if [[ -n $adjacent ]]; then bash tests/check-routequeue.sh > "$out/rq.txt" 2>&1 & r=$!; fi
wait $f; frc=$?
echo "== fleet 7 12345 300 (motion limits) exit $frc"; grep -E '^(Key|Mean|First|JERK)' "$out/fleet.txt" || tail -20 "$out/fleet.txt"
(( frc == 0 )) || rc=1
[[ -n $adjacent ]] || exit $rc
wait $r; rrc=$?
echo "== check-routequeue exit $rrc"; grep -E '^(Key|Mean|First)' "$out/rq.txt" || tail -20 "$out/rq.txt"
(( rrc == 0 )) || rc=1
if [ -n "${NOSECLEAR:-}" ]; then
  echo "== check-noseclear"; bash tests/check-noseclear.sh | grep -E '^(Key|Mean|First)' ; nrc=${PIPESTATUS[0]}; echo "exit $nrc"; (( nrc == 0 )) || rc=1
fi
exit $rc

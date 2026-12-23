#!/bin/bash
# Street 201 east of the Qanat bridge: the clipped hedge behind the walk on the approach and the understorey and
# screen masses in garden 1035999942 beyond the water (docs/CanalVerge.md). Portable C++23; lane: test (Linux).
# Needs src/Landscape.cpp with the CanalVerge hook (job hook.patch until the lead integrates it).
# --related adds the crest lamps, Garden201, verge, verge clearance and landscape checks (export VERGE_MIN_GREEN=9900
# as tests/check-vergeclear.sh does).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-canalverge.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Roads,Terrain,Map,Motion}.cpp src/Landscape*.cpp |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
checks=(tests/CanalVergeTest.cpp)
[[ "${1:-}" == --related ]] && checks+=(tests/{CanalLamps,Garden201,Verge,VergeClear,Landscape}Test.cpp)
status=0
for test in "${checks[@]}"; do
  echo "$test"
  "$CXX" -std=c++23 -Wall -Wextra -O1 -Isrc "$test" "$out"/*.o -o "$out/check"
  "$out/check" assets/pearl.map || status=1
done
exit "$status"

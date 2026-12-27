#!/bin/bash
# Street 201 over the Qanat: measured west lanterns, garden path lantern, no inferred east-verge lamps up the rise
# (docs/CanalLamps.md). Portable C++26; lane: test (Linux). --related adds the verge, verge clearance, landscape and Garden201 checks
# (export VERGE_MIN_GREEN=9900 as tests/check-vergeclear.sh does).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-canallamps.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{Roads,Terrain,Map,Motion}.cpp src/Landscape*.cpp |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
checks=(tests/CanalLampsTest.cpp)
[[ "${1:-}" == --related ]] && checks+=(tests/{Verge,VergeClear,Landscape,Garden201}Test.cpp)
status=0
for test in "${checks[@]}"; do
  echo "$test"
  "$CXX" -std=c++26 -Wall -Wextra -O1 -Isrc "$test" "$out"/*.o -o "$out/check"
  "$out/check" assets/pearl.map || status=1
done
exit "$status"

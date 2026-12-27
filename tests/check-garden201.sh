#!/bin/bash
# Street 201, second Qanat crossing. Portable Linux check.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-garden201.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
sources=(src/{Roads,Terrain,Map,Motion}.cpp src/Landscape*.cpp)
checks=(tests/Garden201Test.cpp)
if [[ "${1:-}" == --related ]]; then
  sources+=(src/{Signs,SignsModels}.cpp)
  checks+=(tests/{VeneziaGarden,VeneziaGatehouses,Landscape,VergeClear,Washingtonia,Verge,ParkGrade}Test.cpp tests/MalazLanterns.cpp)
fi
printf '%s\n' "${sources[@]}" |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++26 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
status=0
for test in "${checks[@]}"; do
  echo "$test"
  "$CXX" -std=c++26 -Wall -Wextra -O1 -Isrc "$test" "$out"/*.o -o "$out/check"
  "$out/check" || status=1
done
exit "$status"

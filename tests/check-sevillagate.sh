#!/bin/bash
# Sevilla Street gate piers and UDC slab on the real map (portable C++20). Lane: test (Linux).
# --related also runs the existing StreetLife layer check.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-sevillagate.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' src/{StreetLife,StreetLifeModels,Signs,SignsModels,Roads,Terrain,Map,Motion}.cpp src/Landscape*.cpp tests/SevillaGateTest.cpp |
  xargs -P 3 -n 1 bash -ec '"$CXX" -std=c++20 -O1 -Wall -Wextra -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check" assets/pearl.map
if [[ "${1:-}" == --related ]]; then bash tests/check-streetlife.sh; fi

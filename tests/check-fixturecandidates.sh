#!/bin/bash
# Inspect Motion's own private grid and contact routine in a single test TU, as in check-abrajslip.sh.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-fixturecandidates.XXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
extra=()
if [[ ${1:-} == --key1 ]]; then
  extra=(-DPEARL_KEY1 src/Map.cpp src/Landscape*.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp)
fi
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc -fno-access-control tests/FixtureCandidatesTest.cpp "${extra[@]}" -o "$out/check"
"$out/check"

#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-vergewater.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
flags=(-std=c++26 -O1 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -DPEARL_VERGE_WATER=0 tests/VergeWaterTest.cpp -o "$out/check"
"$out/check"
"${CXX:-c++}" "${flags[@]}" tests/VergeWaterTest.cpp src/Map.cpp src/Roads.cpp -o "$out/check"
"$out/check"

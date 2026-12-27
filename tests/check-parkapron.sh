#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-parkapron.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
flags=(-std=c++26 -O1 -Wall -Wextra -Isrc)
"${CXX:-c++}" "${flags[@]}" -DPEARL_PARK_APRON=0 tests/ParkApronTest.cpp -o "$out/check"
"$out/check"
"${CXX:-c++}" "${flags[@]}" tests/ParkApronTest.cpp src/Map.cpp src/Roads.cpp -o "$out/check"
"$out/check"

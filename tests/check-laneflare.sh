#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-laneflare.XXXXXXXX")
trap 'rm -f "$out/probe.o" "$out/check"; rmdir "$out"' EXIT
cxx=${CXX:-c++}
flags=(-std=c++26 -Wall -Wextra -O1 -Isrc)
"$cxx" "${flags[@]}" -fno-access-control -c tests/LaneFlareTest.cpp -o "$out/probe.o"
"$cxx" "${flags[@]}" "$out/probe.o" src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check"

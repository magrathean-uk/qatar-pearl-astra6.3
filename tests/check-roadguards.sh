#!/bin/bash
# Road footprint queries against plain searches and the Sevilla island clearance on the real map (portable C++23).
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-roadguards.XXXXXXXX")
trap 'rm -f "$out/probe.o" "$out/check"; rmdir "$out"' EXIT
cxx=${CXX:-c++}
flags=(-std=c++23 -Wall -Wextra -O2 -Isrc)
"$cxx" "${flags[@]}" -fno-access-control -c tests/RoadGuardsTest.cpp -o "$out/probe.o"
"$cxx" "${flags[@]}" "$out/probe.o" src/Map.cpp -o "$out/check"
"$out/check"

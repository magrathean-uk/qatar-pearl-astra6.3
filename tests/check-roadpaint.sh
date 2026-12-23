#!/bin/bash
# Road paint seating on the real map (portable C++20): dense paint check plus the stock road checks. Lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-roadpaint.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc -c src/Roads.cpp -o "$out/Roads.o" &
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc -c src/Map.cpp -o "$out/Map.o" &
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc -c tests/RoadPaintTest.cpp -o "$out/RoadPaintTest.o" &
wait
"${CXX:-c++}" "$out/RoadPaintTest.o" "$out/Roads.o" "$out/Map.o" -o "$out/roadpaint-test"
"$out/roadpaint-test" assets/pearl.map

#!/bin/bash
# Corso Venezia canal bridge rail and paint on the real map (portable C++26). Lane: test (Linux). docs/VeneziaRail.md
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-veneziarail.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc -c src/Roads.cpp -o "$out/Roads.o" &
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc -c src/Map.cpp -o "$out/Map.o" &
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc -c tests/VeneziaRailTest.cpp -o "$out/VeneziaRailTest.o" &
wait
"${CXX:-c++}" "$out/VeneziaRailTest.o" "$out/Roads.o" "$out/Map.o" -o "$out/veneziarail-test"
"$out/veneziarail-test" assets/pearl.map

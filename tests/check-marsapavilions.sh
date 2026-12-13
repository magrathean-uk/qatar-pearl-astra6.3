#!/bin/bash
# Focused portable check for the St Regis crossing kit (src/LandmarksMarsaSpan.hpp).
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marsapavilions.XXXXXX")
trap 'rm -rf "$out"' EXIT
flags=(-std=c++20 -O1 -Wall -Wextra -Werror -Isrc)
"${CXX:-c++}" "${flags[@]}" -c src/Landmarks.cpp -o "$out/model.o" & a=$!
"${CXX:-c++}" "${flags[@]}" -c src/Map.cpp -o "$out/map.o" & b=$!
"${CXX:-c++}" "${flags[@]}" -c tests/MarsaPavilionsTest.cpp -o "$out/test.o" & c=$!
wait $a; wait $b; wait $c
"${CXX:-c++}" "$out/test.o" "$out/model.o" "$out/map.o" -o "$out/check"
"$out/check"

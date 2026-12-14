#!/bin/bash
# Marsa Arabia plaza (Street 110 throughabout) contact probe on the real map (portable C++20). Lane: test (Linux).
# MARSA_PPM=<dir> writes a top-down raster; MARSA_BASELINE=1 reports without failing.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-marsaplaza.XXXXXX")"
trap 'rm -rf "$out"' EXIT
for f in src/Roads.cpp src/Map.cpp tests/MarsaPlazaTest.cpp src/Landscape*.cpp; do
  "${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc -c "$f" -o "$out/$(basename "$f" .cpp).o" &
done
wait
"${CXX:-c++}" "$out"/*.o -o "$out/marsaplaza-test"
"$out/marsaplaza-test" assets/pearl.map

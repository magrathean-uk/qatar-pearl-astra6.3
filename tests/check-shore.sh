#!/bin/bash
# Coastal water guide (docs/Shore.md): bake twice from the real map, check format, bounds, determinism and
# real-map properties of the fresh bake and of the committed assets/sky/shore.rg8. Lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-shore.XXXXXX")"
trap 'rm -rf "$out"' EXIT
cxx="${CXX:-c++} -std=c++20 -O2 -Wall -Wextra -Isrc"
for s in src/Terrain*.cpp src/Roads.cpp src/Map.cpp tools/coast/bake.cpp tests/check-shore.cpp; do
  $cxx -c "$s" -o "$out/$(basename "$s" .cpp).o" &
done
wait
common=$(ls "$out"/*.o | grep -v -e '/bake.o$' -e '/check-shore.o$')
$cxx "$out/bake.o" $common -o "$out/bake"
$cxx "$out/check-shore.o" $common -o "$out/check"
"$out/bake" assets/pearl.map "$out/a.rg8"
"$out/bake" assets/pearl.map "$out/b.rg8" >/dev/null
"$out/check" assets/pearl.map "$out/a.rg8" "$out/b.rg8" assets/sky/shore.rg8

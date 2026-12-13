#!/bin/bash
# Exact terrain ground packing on the supplied map, portable C++20. See docs/TerrainPack.md.
# Once src/Terrain.cpp carries the hook, it also builds the layer without it and
# compares every expanded triangle corner, instance and barrier byte for byte.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-terrainpack.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export CXX=${CXX:-c++}
mkdir -p "$out/ref"
hooked=0
if grep -q 'TerrainPack hook' src/Terrain.cpp; then
  hooked=1
  sed '/TerrainPack hook/d' src/Terrain.cpp > "$out/ref/Terrain.cpp"
fi
{
  echo "src/Terrain.cpp $out/Terrain.o"
  echo "src/Roads.cpp $out/Roads.o"
  echo "src/Map.cpp $out/Map.o"
  echo "tests/TerrainPackTest.cpp $out/Test.o -Wall -Wextra -Werror"
  if [ "$hooked" = 1 ]; then echo "$out/ref/Terrain.cpp $out/ref/Terrain.o"; fi
} | xargs -P 3 -L 1 bash -ec '"$CXX" -std=c++20 -O2 -Isrc "${@:3}" -c "$1" -o "$2"' _
"$CXX" "$out/Test.o" "$out/Terrain.o" "$out/Roads.o" "$out/Map.o" -o "$out/check"
if [ "$hooked" = 1 ]; then
  "$CXX" "$out/Test.o" "$out/ref/Terrain.o" "$out/Roads.o" "$out/Map.o" -o "$out/ref/check"
  "$out/ref/check" dump "$out/ref.bin"
  "$out/check" dump "$out/packed.bin"
  cmp "$out/ref.bin" "$out/packed.bin"
  echo "hooked terrain matches the unpacked build corner for corner"
  "$out/check" --hooked
else
  "$out/check"
fi

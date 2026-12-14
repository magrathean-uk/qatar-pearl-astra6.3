#!/bin/bash
# Floresta fountain (FashtBasin.hpp): registration, budget, geometry, spray clock,
# LOD. When src/Terrain.cpp carries the hook it also builds the terrain on the
# real map. Portable C++20, own memory and time ceiling. Lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-fashtbasin.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
limit=""
command -v timeout >/dev/null 2>&1 && limit="timeout 170"
flags=(-std=c++20 -O1 -Wall -Wextra -Werror -D_GLIBCXX_ASSERTIONS -Isrc)
if grep -q 'fashtbasin::' src/Terrain.cpp; then
  "${CXX:-c++}" "${flags[@]}" -DFASHT_TERRAIN tests/FashtBasinTest.cpp src/Terrain*.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
else
  "${CXX:-c++}" "${flags[@]}" tests/FashtBasinTest.cpp src/Map.cpp -o "$out/check"
fi
( ulimit -v 2300000 2>/dev/null || true; exec $limit "$out/check" assets/pearl.map )

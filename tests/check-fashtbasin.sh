#!/bin/bash
# Floresta fountain (FashtBasin.hpp): registration, budget, geometry, spray clock,
# LOD. It also builds the terrain on the real map, so src/Terrain.cpp must carry
# the call that builds the fountain. Portable C++23, own memory and time ceiling. Lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-fashtbasin.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
limit=""
command -v timeout >/dev/null 2>&1 && limit="timeout 170"
flags=(-std=c++23 -O1 -Wall -Wextra -Werror -D_GLIBCXX_ASSERTIONS -Isrc)
grep -q 'fashtbasin::build(' src/Terrain.cpp || { echo "FAIL Terrain.cpp lacks the FashtBasin hook (the fashtbasin::build call)"; exit 1; }
"${CXX:-c++}" "${flags[@]}" -DFASHT_TERRAIN tests/FashtBasinTest.cpp src/Terrain*.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
( ulimit -v 2300000 2>/dev/null || true; exec $limit "$out/check" assets/pearl.map )

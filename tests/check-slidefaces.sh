#!/bin/bash
# Pool slide faces: the slide check (indexed top, rim and canopy, shared band boxes,
# no repeated triangle) and the Landmarks check that integrates it. Every compiled
# binary runs under a 1.5 GB address-space ceiling and a 90 s timeout.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-slidefaces.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
cxx="${CXX:-c++}"
flags=(-std=c++23 -O1 -Wall -Wextra -Werror -Isrc)
"$cxx" "${flags[@]}" -D_GLIBCXX_ASSERTIONS tests/PoolSlidesTest.cpp src/Map.cpp -o "$out/slides"
"$cxx" "${flags[@]}" -c src/Landmarks.cpp -o "$out/model.o"
"$cxx" "${flags[@]}" -c src/Map.cpp -o "$out/map.o"
"$cxx" "${flags[@]}" tests/LandmarksTest.cpp "$out/model.o" "$out/map.o" -o "$out/landmarks"
limit=""
command -v timeout >/dev/null 2>&1 && limit="timeout 90"
( ulimit -v 1500000; exec $limit "$out/slides" assets/pearl.map )
( ulimit -v 1500000; exec $limit "$out/landmarks" )
echo "slidefaces ok"

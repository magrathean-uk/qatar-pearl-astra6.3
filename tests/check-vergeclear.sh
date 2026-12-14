#!/bin/bash
# Landscape lane clearance on the real map: footprints and actual LOD0 meshes against every carriageway,
# open tunnel approaches and the raised St Regis deck. Portable C++20; lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-vergeclear.XXXXXXXX")
trap 'rm -f "$out/vergeclear"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/VergeClearTest.cpp src/Landscape*.cpp src/Map.cpp -o "$out/vergeclear"
# Floor for trees plus palms on the shipped map (9996 before this check, 9957 with it).
VERGE_MIN_GREEN=${VERGE_MIN_GREEN:-9900} "$out/vergeclear" assets/pearl.map

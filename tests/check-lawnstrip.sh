#!/bin/bash
# Street 201 park verge (docs/Street201Verge.md) over Terrain and Roads on the real map. Portable C++23; lane: test (Linux).
# tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-lawnstrip.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/LawnStripTest.cpp src/Terrain*.cpp src/Roads.cpp src/Map.cpp -o "$out/lawnstrip-test"
"$out/lawnstrip-test" assets/pearl.map

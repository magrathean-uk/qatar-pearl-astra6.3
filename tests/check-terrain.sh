#!/bin/bash
# Terrain layer checks on the real map (portable C++23). Lane: test (Linux); tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-terrain.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/TerrainTest.cpp src/Terrain*.cpp src/Roads.cpp src/Map.cpp -o "$out/terrain-test"
"$out/terrain-test" assets/pearl.map

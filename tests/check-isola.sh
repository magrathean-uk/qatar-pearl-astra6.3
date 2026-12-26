#!/bin/bash
# Isola Dana, Ras Saihan causeway and eastern beaches on the real map (portable C++26). Lane: test (Linux); tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-isola.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc tests/IsolaTest.cpp src/Terrain*.cpp src/Roads.cpp src/Motion.cpp src/Map.cpp -o "$out/isola-test"
"$out/isola-test" assets/pearl.map

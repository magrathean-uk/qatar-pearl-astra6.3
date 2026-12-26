#!/bin/bash
# Road LOD handoff (every road) and Ras Saihan bridge supports, on the real map. Lane: test (Linux); tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-roadspan.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc tests/RoadSpanTest.cpp src/Roads.cpp src/Map.cpp -o "$out/roadspan-test"
"$out/roadspan-test" assets/pearl.map

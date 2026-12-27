#!/bin/bash
# Real map and road meshes, portable Linux lane. No native renderer or survey images.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-splitter.XXXXXXXX")
trap 'rm -f "$out/splitter"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc tests/SplitterTest.cpp \
  src/Roads.cpp src/Map.cpp src/Motion.cpp src/Terrain.cpp -o "$out/splitter"
"$out/splitter"

#!/bin/bash
# Ras Bu Al Rubbi villas (docs/Rubbi.md): plots, barriers, clearances and meshes on the real map. Lane: test (Linux);
# tests/run.sh picks it up. Builds Roads, Terrain and Landscape for the clearance probes (about a minute on one core).
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-rubbi.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc tests/RubbiTest.cpp src/Landmarks.cpp src/Roads.cpp src/Terrain.cpp \
  src/Landscape.cpp src/LandscapeFurniture.cpp src/LandscapePlants.cpp src/LandscapeSmall.cpp src/Map.cpp -o "$out/rubbi-test"
"$out/rubbi-test" assets/pearl.map

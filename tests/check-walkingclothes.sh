#!/bin/bash
# WalkingClothes checks (docs/WalkingClothes.md): walker cloth, limbs, hands and shoes; budgets, symmetry, anchors, robe
# envelope on the real routes. Portable C++23; lane: test (Linux). tests/run.sh picks it up.
# WALKINGCLOTHES_PPM=<dir> also writes CPU raster renders at 3, 10 and 25 m from car eye height.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-walkingclothes.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/WalkingClothesTest.cpp src/StreetLife.cpp src/StreetLifeModels.cpp src/Roads.cpp src/Map.cpp -o "$out/walkingclothes-test"
"$out/walkingclothes-test" assets/pearl.map

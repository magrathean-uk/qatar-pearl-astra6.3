#!/bin/bash
# Solid pieces supplied by the features (src/SolidShapes.hpp) against Motion on the real map: lane clearance, unchanged
# drives, one run into each piece, and near-road geometry without contact by feature. Portable C++26; lane: test (Linux).
# The build stays in the printed folder. Set PEARL_SOLIDS_OUT to choose it.
set -eu
cd "$(dirname "$0")/.."
out=${PEARL_SOLIDS_OUT:-$(mktemp -d "${TMPDIR:-/tmp}/pearl-solids.XXXXXX")}
mkdir -p "$out"
echo "Build folder $out"
export out CXX="${CXX:-c++}"
printf '%s\n' tests/SolidsTest.cpp src/{Map,Motion,Roads,Districts,Landmarks,Signs,SignsModels,StreetLife,StreetLifeModels}.cpp src/Landscape*.cpp |
    xargs -P 4 -n 1 bash -ec '"$CXX" -std=c++26 -O2 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check"

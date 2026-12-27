#!/bin/bash
# Medina Centrale restaurant walk (docs/MedinaLife.md): terraces, diners and walkers on the real map over the Terrain,
# Roads, Districts, Landmarks and Landscape layers. Portable C++26; lane: test (Linux). tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-medina.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc tests/MedinaLifeTest.cpp src/StreetLife.cpp src/StreetLifeModels.cpp src/Terrain*.cpp src/Roads.cpp src/Districts.cpp src/Landmarks*.cpp src/Landscape*.cpp src/Map.cpp -o "$out/medina-test"
"$out/medina-test" assets/pearl.map

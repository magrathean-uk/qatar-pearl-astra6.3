#!/bin/bash
# Faces checks (docs/Faces.md): sculpted heads of the walkers and the quay guests. Crossed geometry between head parts, features
# on the skin, cloth clear of the face opening, hot spot rays to eyes, nose and mouth, anchors, budgets, build cost.
# Portable C++23; lane: test (Linux). tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-faces.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/FacesTest.cpp src/StreetLifeModels.cpp -o "$out/faces-test"
"$out/faces-test"

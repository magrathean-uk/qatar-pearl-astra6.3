#!/bin/bash
# Tyre gap measurement (docs/TyreGap.md). Portable C++20; run on Linux:
#   hostman-run the-pearl-qatar --src <stage> -- bash tools/measure/tyre_gap.sh
set -eu
cd "$(dirname "$0")/../.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-tyregap.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tools/measure/tyre_gap.cpp \
  src/Motion.cpp src/Vehicles.cpp src/Terrain.cpp src/Roads.cpp src/Map.cpp -o "$out/tyre_gap"
"$out/tyre_gap"

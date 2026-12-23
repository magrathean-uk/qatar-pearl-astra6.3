#!/bin/bash
# Focused Linux terrain integration on the registered chart. Discovered by tests/run.sh.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-farcoast.XXXXXX")"
trap 'rm -f "$out/farcoast" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc \
    tests/FarCoastTest.cpp src/Terrain.cpp src/Roads.cpp src/Map.cpp -o "$out/farcoast"
"$out/farcoast"

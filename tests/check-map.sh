#!/bin/bash
# Map reader and asset checks (portable). Run from the repo root; tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pearl-map-test.$$"
${CXX:-c++} -std=c++26 -O2 -Wall -Wextra -Isrc tests/MapTest.cpp src/Map.cpp -o "$out"
trap 'rm -f "$out"' EXIT
"$out" assets/pearl.map

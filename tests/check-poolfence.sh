#!/bin/bash
# Drive 23 pool fence: geometry, footprint, LOD bands and wall contact. Portable, no native app.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-poolfence.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc tests/PoolFenceTest.cpp src/Map.cpp -o "$out/check"
"$out/check" assets/pearl.map

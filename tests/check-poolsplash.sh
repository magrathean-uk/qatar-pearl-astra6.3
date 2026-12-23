#!/bin/bash
# Drive 23 slide pool water: guard, budget, LOD centres, flight physics,
# landings, clearances and GPU admission. Portable C++23, no native app; the
# check runs under its own memory and time ceiling.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-poolsplash.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -D_GLIBCXX_ASSERTIONS -Isrc tests/PoolSplashTest.cpp src/Map.cpp -o "$out/check"
limit=""
command -v timeout >/dev/null 2>&1 && limit="timeout 100"
( ulimit -v 1600000 2>/dev/null || true; exec $limit "$out/check" assets/pearl.map )

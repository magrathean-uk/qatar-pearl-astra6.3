#!/bin/bash
# Drive 23 pool club pavilions, shade fan and deck furniture. Portable, no native app.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-poolclub.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc tests/PoolClubTest.cpp src/Map.cpp -o "$out/check"
"$out/check" assets/pearl.map

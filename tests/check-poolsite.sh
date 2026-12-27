#!/bin/bash
# Drive 23 pool site survey frame and map controls. Portable, no native app.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-poolsite.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc tests/PoolSiteTest.cpp src/Map.cpp -o "$out/check"
"$out/check" assets/pearl.map

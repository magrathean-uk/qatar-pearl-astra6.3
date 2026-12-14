#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-lions.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc \
    tests/VeneziaLionsTest.cpp src/Map.cpp src/Terrain.cpp src/Roads.cpp -o "$out/check"
"$out/check"

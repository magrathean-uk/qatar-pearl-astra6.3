#!/bin/bash
# Street 201 opening east verge: measured fan palm stems, sapling, lanterns, open lawn (docs/VergeTrees.md). Lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-fanrow.XXXXXX")
trap 'rm -rf "$out"' EXIT
${CXX:-c++} -std=c++23 -O2 -Wall -Wextra -Isrc tests/VergeTest.cpp src/Landscape*.cpp src/Map.cpp -o "$out/check"
"$out/check" assets/pearl.map

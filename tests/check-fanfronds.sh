#!/bin/bash
# Street 201 fan shape and LOD budgets. Templates only, portable C++23.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp "${TMPDIR:-/tmp}/pearl-fanfronds.XXXXXXXX")
trap 'rm -f "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/FanFrondsTest.cpp src/LandscapePlants.cpp -o "$out"
"$out"

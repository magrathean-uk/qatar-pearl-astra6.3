#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-resort.XXXXXX")
trap 'rm -f "$out/resort" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc tests/ResortTest.cpp src/Map.cpp -o "$out/resort"
"$out/resort"

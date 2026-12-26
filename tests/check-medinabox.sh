#!/bin/bash
# Portable check of the rendered junction, including the unchanged map with a road ID masked.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-medinabox.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc tests/MedinaBoxTest.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check"

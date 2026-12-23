#!/bin/bash
# Washingtonia crown geometry and silhouette. Portable C++20, Linux lane.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp "${TMPDIR:-/tmp}/pearl-washingtonia.XXXXXXXX")
trap 'rm -f "$out"' EXIT
"${CXX:-c++}" -std=c++23 -Wall -Wextra -O2 -Isrc tests/WashingtoniaTest.cpp src/Landscape*.cpp src/Map.cpp -o "$out"
"$out" "$@"

#!/bin/bash
# Sevilla Street slip gore and splitter on the real map (portable C++23). Lane: test (Linux).
# SEVILLAISLAND_PPM=<file> also writes a top-down view of the junction.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-sevillaisland.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc tests/SevillaIslandTest.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check" assets/pearl.map

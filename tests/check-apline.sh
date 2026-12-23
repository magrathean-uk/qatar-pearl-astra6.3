#!/bin/bash
# Six mapped right turns, with and without traffic, on the portable Linux lane.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-apline.XXXXXXXX")
trap 'rm -f "$out/pilot-line"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/PilotLineTest.cpp src/Motion.cpp src/Map.cpp -o "$out/pilot-line"
"$out/pilot-line"

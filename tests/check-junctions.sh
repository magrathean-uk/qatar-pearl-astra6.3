#!/bin/bash
# Qanat junction flow (docs/JunctionFlow.md): the old and active tour and hands-free P through the junction at
# -300,-940.6 on the real map, no gridlock, no hits, a minimum distance for hands-free P, and no two traffic bodies
# overlapping at full size, bumper to bumper and side to side. Portable C++26; lane: test (Linux).
# Default about 20 s; --long adds launch delays 0-2 s and start offsets (several minutes); --debug dumps stalls.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-junctions.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Isrc tests/JunctionFlowTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check-junctions"
"$out/check-junctions" "$@"

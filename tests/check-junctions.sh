#!/bin/bash
# Qanat junction flow (docs/JunctionFlow.md): the old and active tour and hands-free P through the junction at
# -300,-940.6 on the real map, no gridlock, no hits, traffic clear of each other. Portable C++20; lane: test (Linux).
# Default about 20 s; --long adds launch delays 0-2 s and start offsets (several minutes); --debug dumps stalls.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-junctions.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/JunctionFlowTest.cpp src/Motion.cpp src/Map.cpp -o "$out/check-junctions"
"$out/check-junctions" "$@"

#!/bin/bash
# Palm and clipped hedge template checks (crown tone and density, LOD agreement, no pole, flush sprigs).
# Portable C++26, templates only; lane: test (Linux), a few seconds.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pearl-palms-test.$$"
trap 'rm -f "$out"' EXIT
${CXX:-c++} -std=c++26 -O2 -Wall -Wextra -Isrc tests/PalmTest.cpp src/LandscapePlants.cpp src/LandscapeSmall.cpp -o "$out"
"$out"

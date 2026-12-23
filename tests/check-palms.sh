#!/bin/bash
# Palm, clipped hedge and periwinkle template checks (crown tone and density, LOD agreement, no pole, flush sprigs,
# loose bloom clumps). Portable C++23, templates only; lane: test (Linux), a few seconds.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pearl-palms-test.$$"
trap 'rm -f "$out"' EXIT
${CXX:-c++} -std=c++23 -O2 -Wall -Wextra -Isrc tests/PalmTest.cpp src/LandscapePlants.cpp src/LandscapeSmall.cpp -o "$out"
"$out"

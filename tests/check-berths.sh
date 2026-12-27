#!/bin/bash
# Measured Pier A and B berths (src/WestBerths.hpp, docs/PierAB.md) on the real map (portable C++26). Lane: test (Linux); tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-berths.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Werror -Isrc tests/BerthsTest.cpp src/StreetLife.cpp src/StreetLifeModels.cpp src/Roads.cpp src/Map.cpp -o "$out/berths-test"
"$out/berths-test" assets/pearl.map

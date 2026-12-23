#!/bin/bash
# Ras Saihan turning circle (docs/TurningCircle.md) on the real map. Lane: test (Linux); tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-turncircle.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/TurningCircleTest.cpp src/Roads.cpp src/Map.cpp -o "$out/turncircle-test"
"$out/turncircle-test" assets/pearl.map

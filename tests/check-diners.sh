#!/bin/bash
# Seated guests at the Qanat canal-front terraces (docs/QuayGuests.md) on the real map over Terrain, Roads and Landscape.
# Portable C++20; lane: test (Linux). tests/run.sh picks it up.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-diners.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/QuayGuestsTest.cpp src/Terrain*.cpp src/Roads.cpp src/Landscape*.cpp src/Map.cpp -o "$out/diners-test"
"$out/diners-test" assets/pearl.map

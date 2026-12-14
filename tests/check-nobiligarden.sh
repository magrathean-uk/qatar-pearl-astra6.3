#!/bin/bash
# Corso Venezia trees and lamps at the Nobili link (docs/NobiliGarden.md). Portable C++20; lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp "${TMPDIR:-/tmp}/pearl-nobiligarden.XXXXXX")
trap 'rm -f "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Isrc tests/NobiliGardenTest.cpp src/Landscape*.cpp src/Map.cpp -o "$out"
"$out" assets/pearl.map

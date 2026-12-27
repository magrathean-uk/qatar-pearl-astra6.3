#!/bin/bash
# Linux test lane, road export only. No Motion or platform renderer.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-roadfaces.XXXXXXXX")
trap 'rm -f "$out/roadfaces"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc tests/RoadFacesTest.cpp \
  src/Roads.cpp src/Map.cpp -o "$out/roadfaces"
"$out/roadfaces"

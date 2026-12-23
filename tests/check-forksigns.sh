#!/bin/bash
# Portable Gewan signs and wall terminals, including the measured road seats.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-forksigns.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc tests/ForkSignsTest.cpp \
  src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check"

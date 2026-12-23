#!/bin/bash
# Real road surfaces and player contact on both canal crossings. Linux, C++20.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-canaldeck.XXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc tests/CanalDeckTest.cpp \
  src/Motion.cpp src/Roads.cpp src/Map.cpp src/Vehicles.cpp -o "$out/check"
"$out/check"

#!/bin/bash
# Al Safliya arrival arch checks (src/SafliyaArch.hpp through the Signs plan, obstacles and templates). Portable C++23; lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pearl-safliyaarch-test.$$"
trap 'rm -f "$out"' EXIT
${CXX:-c++} -std=c++23 -O2 -Wall -Wextra -Isrc tests/SafliyaArchTest.cpp src/Signs.cpp src/SignsModels.cpp src/Roads.cpp src/Map.cpp -o "$out"
"$out" assets/pearl.map

#!/bin/bash
# Abraj approach roadside rhythm against the registered film stations. Portable C++20; lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/pearl-boulevard-test.$$"
trap 'rm -f "$out"' EXIT
${CXX:-c++} -std=c++23 -O2 -Wall -Wextra -Isrc tests/BoulevardTest.cpp src/Landscape*.cpp src/Map.cpp -o "$out"
"$out" assets/pearl.map "${1:-}"

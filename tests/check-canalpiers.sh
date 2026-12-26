#!/bin/bash
# Street 201 west parapet. Real Roads geometry and contact faces, no renderer.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-canalpiers.XXXXXXXX")
trap 'rm -f "$out/test"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc tests/CanalPiersTest.cpp \
  src/Roads.cpp src/Map.cpp -o "$out/test"
"$out/test"

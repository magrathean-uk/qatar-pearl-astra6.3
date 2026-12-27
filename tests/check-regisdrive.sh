#!/bin/bash
# Real road meshes and Motion, portable Linux lane.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-regisdrive.XXXXXXXX")
trap 'rm -f "$out/drive"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc tests/RegisDriveTest.cpp \
  src/Roads.cpp src/Map.cpp src/Motion.cpp -o "$out/drive"
"$out/drive"

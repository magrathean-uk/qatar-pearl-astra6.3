#!/bin/bash
# The same map, sign plan and Motion graph used by key 2. No native app.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-abraj.XXXXXX")"
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Isrc tests/AbrajTest.cpp \
  src/Map.cpp src/Motion.cpp src/Roads.cpp src/Signs.cpp src/SignsModels.cpp -o "$out/check"
"$out/check"

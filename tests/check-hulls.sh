#!/bin/bash
# Linux test lane. Exercise real placement and culling without building the native app.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-hulls.XXXXXX")"
trap 'rm -f "$out/hulls" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc \
  tests/HullsTest.cpp src/StreetLife.cpp src/StreetLifeModels.cpp src/Roads.cpp src/Map.cpp -o "$out/hulls"
"$out/hulls" assets/pearl.map

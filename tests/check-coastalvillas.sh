#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-coast.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Isrc tests/CoastalVillasTest.cpp \
    src/Terrain*.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check"

#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-malazhorse.XXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc \
    tests/MalazHorseTest.cpp src/Map.cpp src/Terrain.cpp src/Roads.cpp src/Motion.cpp src/Landscape*.cpp src/Landmarks.cpp -o "$out/check"
"$out/check" "$@"

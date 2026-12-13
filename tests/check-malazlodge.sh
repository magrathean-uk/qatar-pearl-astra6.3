#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-malazlodge.XXXXXX")
trap 'if [ -f "$out/check" ]; then unlink "$out/check"; fi; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc \
    tests/MalazLodgeTest.cpp src/Map.cpp src/Roads.cpp src/Terrain.cpp src/Landscape*.cpp \
    src/Signs.cpp src/SignsModels.cpp src/Districts.cpp -o "$out/check"
"$out/check"

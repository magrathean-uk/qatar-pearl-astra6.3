#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-malazcourt.XXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc \
    tests/MalazCourtTest.cpp src/Map.cpp src/Roads.cpp src/Terrain.cpp src/Landscape*.cpp \
    src/Signs.cpp src/SignsModels.cpp src/Motion.cpp src/Landmarks.cpp src/Districts.cpp -o "$out/check"
"$out/check"

#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp "${TMPDIR:-/tmp}/pearl-malazlanterns.XXXXXXXX")
trap 'rm -f "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc \
    tests/MalazLanterns.cpp src/Map.cpp src/Roads.cpp src/Landscape*.cpp \
    src/Signs.cpp src/SignsModels.cpp src/Motion.cpp -o "$out"
"$out"

#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marinavillas.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc tests/MarinaVillasTest.cpp \
    src/Landmarks.cpp src/Map.cpp src/Motion.cpp src/Roads.cpp -o "$out/check"
if [ -n "${MARINA_VILLAS_VIEW_DIR:-}" ]; then mkdir -p "$MARINA_VILLAS_VIEW_DIR"; fi
"$out/check"

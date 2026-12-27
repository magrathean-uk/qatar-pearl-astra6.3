#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-nobililink.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
sources=(tests/NobiliLinkTest.cpp src/Landmarks.cpp src/Map.cpp)
if [ -n "${NOBILI_VIEW_DIR:-}" ]; then
    mkdir -p "$NOBILI_VIEW_DIR"
    sources+=(-DNOBILI_VIEWS src/Districts.cpp src/Roads.cpp src/Landscape*.cpp)
fi
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc "${sources[@]}" -o "$out/check"
"$out/check"

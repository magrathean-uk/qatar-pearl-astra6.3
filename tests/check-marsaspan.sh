#!/bin/bash
# Portable road layer, renderer visibility and Land Cruiser contact.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marsaspan.XXXXXXXX")
trap 'rm -f "$out/span"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Isrc tests/MarsaSpanTest.cpp \
    src/Roads.cpp src/Map.cpp src/Motion.cpp -o "$out/span"
"$out/span"

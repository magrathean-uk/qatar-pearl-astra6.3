#!/bin/bash
# Portable check of the eastbound Pearl Boulevard borders and teeth, with a renamed-way control.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-eastpaint.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc tests/EastPaintTest.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check"

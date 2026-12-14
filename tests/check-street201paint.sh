#!/bin/bash
# Portable check of the Street 201 approach paint (docs/Street201Paint.md): plan, real build and fallback build.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-street201paint.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Isrc tests/Street201PaintTest.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check" assets/pearl.map

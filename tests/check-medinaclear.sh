#!/bin/bash
# Portable check of the flat Medina box surface against a renamed-road control (docs/MedinaClear.md).
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-medinaclear.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Isrc tests/MedinaClearTest.cpp src/Roads.cpp src/Map.cpp -o "$out/check"
"$out/check" "$@"

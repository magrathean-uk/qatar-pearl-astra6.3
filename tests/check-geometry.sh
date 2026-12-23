#!/bin/bash
# Geometry helper checks (src/Geo.hpp). Portable C++20, no dependencies. Lane: test (Linux). Set GEO_OBJ_DIR to dump example OBJs.
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-c++}"
out="$(mktemp -d "${TMPDIR:-/tmp}/geo-check.XXXXXX")"
trap 'rm -rf "$out"' EXIT
"$CXX" -std=c++23 -O1 -Wall -Wextra -Isrc tests/GeometryTest.cpp tests/GeometryExamples.cpp -o "$out/geometry-test"
"$out/geometry-test"

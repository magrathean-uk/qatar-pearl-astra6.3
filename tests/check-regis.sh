#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-regis.XXXXXX")
trap 'rm -f "$out/regis" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc tests/RegisTest.cpp src/Map.cpp -o "$out/regis"
"$out/regis"

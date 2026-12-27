#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-regismonuments.XXXXXX")
trap 'rm -f "$out/islands" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc tests/RegisMonumentsTest.cpp src/Map.cpp -o "$out/islands"
"$out/islands"

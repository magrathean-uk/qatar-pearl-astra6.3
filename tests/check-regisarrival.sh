#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-regis-arrival.XXXXXX")
trap 'rm -f "$out/arrival" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc tests/RegisArrivalTest.cpp src/Map.cpp -o "$out/arrival"
"$out/arrival"

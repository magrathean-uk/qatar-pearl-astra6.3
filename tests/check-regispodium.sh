#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-regispodium.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc \
    tests/RegisPodiumTest.cpp src/Map.cpp -o "$out/check"
"$out/check"

#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-streetsetbacks.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc \
    tests/StreetSetbacksTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"

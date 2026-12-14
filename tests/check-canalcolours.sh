#!/bin/bash
# Street 201 upper elevations on the shipped map. Portable C++20.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-canalcolours.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc \
    tests/CanalColoursTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"

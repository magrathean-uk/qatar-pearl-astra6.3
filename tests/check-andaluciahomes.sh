#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-andaluciahomes.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc \
    tests/AndaluciaHomesTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"

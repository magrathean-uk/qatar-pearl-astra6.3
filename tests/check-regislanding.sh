#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-regislanding.XXXXXXXX")
trap 'rm -f "$out/landing" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc tests/RegisLandingTest.cpp src/Map.cpp -o "$out/landing"
"$out/landing" "$@"

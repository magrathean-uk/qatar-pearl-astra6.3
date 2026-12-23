#!/bin/bash
# Short crossing release geometry (docs/ShortCrossing.md). Portable, no map.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-shortcrossing.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Werror -Isrc tests/ShortCrossingTest.cpp -o "$out/check"
"$out/check"

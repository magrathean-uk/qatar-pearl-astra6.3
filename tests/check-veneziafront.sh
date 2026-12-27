#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-veneziafront.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
if [ -n "${VENEZIA_VIEW_DIR:-}" ]; then mkdir -p "$VENEZIA_VIEW_DIR"; fi
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc \
    tests/VeneziaFrontTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"

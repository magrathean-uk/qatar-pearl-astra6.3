#!/bin/bash
# Street and district names for the window title and saved pictures (tests/AppPlacesTest.cpp).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-appplaces.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O2 -Wall -Wextra -Werror -Isrc tests/AppPlacesTest.cpp src/Map.cpp -o "$out/check"
"$out/check" assets/pearl.map

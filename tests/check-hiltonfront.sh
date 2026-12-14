#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-hiltonfront.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc tests/HiltonFrontTest.cpp src/Map.cpp -o "$out/check"
if [ -n "${HILTON_VIEW_DIR:-}" ]; then mkdir -p "$HILTON_VIEW_DIR"; fi
"$out/check" "${HILTON_VIEW_DIR:-}"

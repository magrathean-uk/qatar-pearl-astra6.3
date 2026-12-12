#!/bin/bash
# Linux test lane. The optional CPU previews use the existing vehicle rasteriser.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-portico.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
if [ -n "${PORTICO_VIEW_DIR:-}" ]; then
    mkdir -p "$PORTICO_VIEW_DIR"
fi
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc \
    tests/PorticoTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"

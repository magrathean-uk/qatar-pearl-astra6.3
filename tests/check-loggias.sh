#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-loggias.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
if [ -n "${LOGGIA_VIEW_DIR:-}" ]; then mkdir -p "$LOGGIA_VIEW_DIR"; fi
"${CXX:-c++}" -std=c++26 -O1 -Wall -Wextra -Werror -Isrc \
    tests/LoggiasTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"

#!/bin/bash
set -eu
: "${CLEAN_DEV_BUILDS:=${TMPDIR:?TMPDIR or CLEAN_DEV_BUILDS must be set}}"
out="$CLEAN_DEV_BUILDS/pearl-capture-portable"
mkdir -p "$out"
"${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -O2 -Isrc tests/check-capture.cpp -o "$out/check-capture"
"$out/check-capture" "$out/manifest.txt"
printf '%s\n' 'Capture parser and tour checks passed'

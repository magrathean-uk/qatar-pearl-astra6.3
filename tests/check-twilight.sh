#!/bin/bash
set -eu
: "${CLEAN_DEV_BUILDS:=${TMPDIR:?TMPDIR or CLEAN_DEV_BUILDS must be set}}"
out="$CLEAN_DEV_BUILDS/pearl-twilight-portable"
mkdir -p "$out"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O2 -Isrc tests/check-twilight.cpp -o "$out/check-twilight"
"$out/check-twilight" .
printf '%s\n' 'Golden-hour sky format, blend and asset checks passed'

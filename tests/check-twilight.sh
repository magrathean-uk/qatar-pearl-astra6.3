#!/bin/bash
set -eu
out=$(mktemp -d "${CLEAN_DEV_BUILDS:-${TMPDIR:-/tmp}}/pearl-twilight.XXXXXXXX")
trap 'rm -f "$out/check-twilight" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O2 -Isrc tests/check-twilight.cpp -o "$out/check-twilight"
"$out/check-twilight" .
printf '%s\n' 'Golden-hour sky format, blend and asset checks passed'

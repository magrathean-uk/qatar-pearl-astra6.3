#!/bin/sh
set -eu
: "${CLEAN_DEV_BUILDS:=${TMPDIR:?TMPDIR or CLEAN_DEV_BUILDS must be set}}"
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
out="$CLEAN_DEV_BUILDS/pearl-temporal-portable"
mkdir -p "$out"
"${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -O1 -I"$root/src" "$root/tests/check-temporal.cpp" -o "$out/check-temporal"
"$out/check-temporal"

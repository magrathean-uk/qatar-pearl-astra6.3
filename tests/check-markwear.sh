#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-markwear.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
for flag in '' -DPEARL_MARK_WEAR=0; do
    "${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -O2 -Isrc $flag tests/MarkWearTest.cpp -o "$out/check"
    "$out/check"
done

#!/bin/bash
# VB6..VB11 crowns (docs/VivaCrown.md). Portable C++26, lane test (Linux).
# Set VIVACROWN_LEGACY=1 to measure the same views without the new crowns.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-vivacrown.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
flags=()
if [ "${VIVACROWN_LEGACY:-0}" = 1 ]; then flags=(-DPEARL_VIVACROWN_OFF); fi
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Werror -Isrc ${flags[@]+"${flags[@]}"} \
    tests/VivaCrownTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
"$out/check"

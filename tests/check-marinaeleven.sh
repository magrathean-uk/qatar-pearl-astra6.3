#!/bin/bash
# Surveyed Tower 11 and its approach. Optionally save isolated CPU views.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marinaeleven.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc \
    tests/MarinaElevenTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
if [[ -n "${1:-}" ]]; then mkdir -p "$1"; fi
"$out/check" "$@"

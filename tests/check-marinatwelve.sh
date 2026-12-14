#!/bin/bash
# Portable Tower 12 geometry. Optional output directory for CPU projections.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-marinatwelve.XXXXXX")
trap 'rm -f "$out/check" && rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -Isrc \
    tests/MarinaTwelveTest.cpp src/Districts.cpp src/Map.cpp -o "$out/check"
if [[ -n "${1:-}" ]]; then mkdir -p "$1"; fi
"$out/check" "$@"

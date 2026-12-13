#!/bin/bash
# Corso Venezia garage apron at Teatro Palazzo 4 (docs/TeatroApron.md). Portable C++20, lane test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-teatroapron.XXXXXXXX")
trap 'rm -f "$out"/*.o "$out/check"; rmdir "$out"' EXIT
export out CXX=${CXX:-c++}
printf '%s\n' tests/TeatroApronTest.cpp src/Roads.cpp src/Map.cpp | xargs -P 2 -n 1 bash -ec '
    "$CXX" -std=c++20 -O2 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/${1##*/}.o"
' _
"$CXX" "$out"/*.o -o "$out/check"
"$out/check" assets/pearl.map
